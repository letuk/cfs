#include "module/assembler.h"
#include "facilities/station_search.h"
#include <math.h>

// Flag of VorRecord and VorResult. Bits 0 to 6 are the VOR_* flags of MAIN.DLL.
enum { STATION_ILS = 0x80 };

// Smallest signals: a VOR, an ILS and an ILS that is reported to the caller.
enum { MIN_ILS_SIGNAL = 0x82, MIN_VOR_SIGNAL = 0x8c, MIN_RESULT_ILS_SIGNAL = 0x9b };

// GLOBAL::loc_select, decides between two localizers on one frequency.
enum LocalizerSelection { LOCALIZER_BY_BEARING, LOCALIZER_KEEP_FIRST };

// 16-bit angle units of a quarter circle. A full circle counts 0xfff0 here.
enum { FULL_CIRCLE = 0xfff0, QUARTER_CIRCLE = 0x3ffc };

#pragma pack(push, 1)
// Optional record behind a VOR or ILS with the position of a separate DME.
struct DmeRecord {
    unsigned char type; // 0x14
    unsigned char unknown01[4];
    unsigned short mark; // +0x05, 0x1234
    unsigned short flags; // +0x07
    unsigned char position[8]; // +0x09, 24-bit coordinates
};

// An ILS record is ten bytes longer than a VOR record: glide slope position and angle.
struct VorRecord {
    unsigned char type;
    unsigned char range; // units of 0x800 meters
    unsigned short frequency;
    unsigned char flags; // +0x04
    unsigned char position[8]; // +0x05, 24-bit coordinates
    unsigned short localizerDirection; // +0x0d, direction for an ILS
    char ident[5];
    char name[24];
    unsigned char glideSlope[10]; // +0x2c, only for an ILS
};

// Record for the receivers in MAIN.DLL. The bytes from localizerDirection to
// glideSlope come from the file unchanged.
struct VorResult {
    unsigned char position[18]; // StationPosition without the range
    unsigned short signal; // +0x12
    unsigned short frequency; // +0x14
    unsigned char flags; // +0x16
    unsigned short range; // +0x17
    unsigned short localizerDirection; // +0x19
    char ident[5];
    char name[24];
    unsigned char glideSlope[10]; // +0x38
    unsigned short dmeFlags; // +0x42, 0 without a separate DME
    unsigned char dmePosition[8]; // +0x44
};
#pragma pack(pop)
typedef char CheckVorRecords[sizeof(DmeRecord) == 0x11 && sizeof(VorRecord) == 0x36 &&
    offsetof(VorResult, dmeFlags) == 0x42 && sizeof(VorResult) == 0x4c ? 1 : -1];

enum { VOR_RECORD_SIZE = offsetof(VorRecord, glideSlope), ILS_RECORD_SIZE = sizeof(VorRecord) };

// Radians to angle units of the localizer direction.
// GLOBAL: FE 0x2074012c
double g_angleScale = 10428.041002255064;
// Size of an entry in the frequency index: a record type and an offset.
// GLOBAL: FE 0x20740134
unsigned char g_frequencyEntrySize = 5;
// GLOBAL: FE 0x20740971
unsigned char g_frequencyIndex;
// GLOBAL: FE 0x20740972
VorResult g_vorResult;
// DME flags and position of the current record.
// GLOBAL: FE 0x207409be
unsigned char g_dmeData[10];
// GLOBAL: FE 0x20740a5f
int g_frequencyEntryPosition;

static void ConsiderVorStation();
static unsigned short LimitVorRange(unsigned short signal, unsigned short range);
static int LimitLocalizer(int signal);
static void ReadDmeData();
static unsigned char GetFrequencyIndex(unsigned short frequency);

// Reconstruction helper. Copies the result and returns its signal. An ILS close to
// the limit does not count.
static int ReturnVorResult(void* record)
{
    if ((g_vorResult.flags & STATION_ILS) && (short)g_vorResult.signal < MIN_RESULT_ILS_SIGNAL) {
        g_vorResult.signal = 0;
        ImportTable.global.state->loc_conflict = 0;
    }
    memcpy(record, &g_vorResult, sizeof(g_vorResult));
    return g_vorResult.signal;
}

// Reconstruction helper. Finds the latitude bands for the frequency in the index of
// the current file, false if the file has no station with this frequency.
static bool FindFrequencyBands()
{
    FS6API* api = ImportTable.api.link;
    const unsigned char entry = (unsigned char)(g_frequencyIndex - (unsigned char)g_currentFile->firstVorFrequency);

    g_frequencyEntryPosition = g_sectionOffset + entry * g_frequencyEntrySize + 1;
    api->file_position_set_abort(g_databaseFile, g_frequencyEntryPosition, POSITION_BEGINNING);
    api->file_read_abort(g_databaseFile, &g_bandPosition, sizeof(g_bandPosition), &g_bytesRead);
    if (!g_bandPosition)
        return false;
    g_bandPosition += g_sectionOffset;
    return true;
}

// Reconstruction helper. Reads all stations of one latitude band.
static void ReadVorBand()
{
    g_recordPosition = g_record.latitudeBand.offset + g_sectionOffset;
    for (;;) {
        // Clears the type of the DME record in case the file ends before it.
        g_record.data[VOR_RECORD_SIZE - 1] = 0;
        g_record.data[ILS_RECORD_SIZE - 1] = 0;
        if (!ReadSceneryRecord(&g_recordPosition, sizeof(VorRecord) + sizeof(DmeRecord)))
            return;
        ConsiderVorStation();
    }
}

// Finds the strongest VOR or ILS. The record keeps the data of the last station if
// none is in range.
// Retail is hand-written assembly.
// Original: FE.DLL 0x20734a3e
// FUNCTION: FE 0x20734a3e
int FindVorStation(unsigned short frequency, const LATLONALT* position, void* record)
{
    BOUNDBOX& bounds = ImportTable.global.state->far_scan_bound;

    EnterCriticalSection(&g_databaseLock);
    g_stationFrequency = frequency;
    g_searchPosition = position;
    BeginSearch();
    SetSearchBounds(g_searchPosition, 0x4c830, &bounds);
    g_vorResult.signal = 0;

    while (NextSceneryFile()) {
        if (!FileInScanBounds(g_currentFile) || !g_currentFile->vorSection)
            continue;
        g_sectionOffset = g_currentFile->vorSection;
        const unsigned char index = GetFrequencyIndex(g_stationFrequency);
        if (index < g_currentFile->firstVorFrequency || index > g_currentFile->lastVorFrequency)
            continue;

        OpenSceneryFile();
        if (FindFrequencyBands()) {
            while (ReadLatitudeBand()) {
                if ((short)((unsigned)bounds.N >> 9) > g_record.latitudeBand.south &&
                    (short)((unsigned)bounds.S >> 9) <= g_record.latitudeBand.north)
                    ReadVorBand();
                g_bandPosition += 9;
            }
        }
        CloseDatabaseFile();
    }

    int result = ReturnVorResult(record);
    LeaveCriticalSection(&g_databaseLock);
    return result;
}

// Reconstruction helper. True if d is below the line through (h0, d0). The slope has
// 16 fractional bits.
static bool BelowRangeLine(int h0, int slope, int d0)
{
    return (int)((__int64)(g_vorOffset.height - h0) * slope >> 16) + d0 >= g_vorOffset.distance;
}

// Limits a VOR to its standard service volume, the result is 0 outside of it. The
// constants are meters for these limits, straight lines connect them:
//   terminal (range up to 25)   25 nm at 500 feet, 45 nm at 9500, 23 nm at 53600
//   low altitude (up to 49)     40 nm at 500 feet, 65 nm at 12500, 51 nm at 68300
//   high altitude               50 nm at 500 feet, 145 nm at 14500, then from 140 nm
//                               to 180 nm at 31500 and 89 nm at 83300
// Without a range there is no limit, within 25, 40, 50 or 100 nm only the height counts.
// AX holds the signal.
// Retail is hand-written assembly.
// Original: FE.DLL 0x20734c7f
// FUNCTION: FE 0x20734c7f
static unsigned short LimitVorRange(unsigned short signal, unsigned short range)
{
    const int height = g_vorOffset.height;
    const int distance = g_vorOffset.distance;
    bool inside;

    if (height > 0x6333) {
        inside = false;
    } else if (height <= 0x98) {
        // Up to 500 feet: within 3 nm, or above 50 feet with 10 feet per nm.
        inside = distance <= 0x15b4 ||
            (height > 0xf && (unsigned)(((unsigned __int64)height << 32) / (unsigned)distance) >= 0x6bdbc0);
    } else if (range == 0) {
        inside = true;
    } else if (range <= 25) {
        if (distance > 0x1458c)
            inside = false;
        else if (height <= 0xb50)
            inside = distance <= 0xb496 || BelowRangeLine(0x98, 0xd8134, 0xb496);
        else
            inside = height <= 0x3fd8 && BelowRangeLine(0xb50, -0x309df, 0x1458c);
    } else if (range < 50) {
        if (distance > 0x1d5f6)
            inside = false;
        else if (height <= 0xee2)
            inside = distance <= 0x12160 || BelowRangeLine(0x98, 0xca921, 0x12160);
        else
            inside = height <= 0x5158 && BelowRangeLine(0xee2, -0x1833f, 0x1d5f6);
    } else {
        if (distance > 0x51630)
            inside = false;
        else if (height <= 0x1144)
            inside = distance <= 0x169b8 || BelowRangeLine(0x98, 0x293b14, 0x169b8);
        else if (height <= 0x2581)
            inside = distance <= 0x2d370 || BelowRangeLine(0x1144, 0xe4bf8, 0x3f4d0);
        else
            inside = distance <= 0x2d370 || BelowRangeLine(0x2581, -0xaa8eb, 0x51630);
    }
    return inside ? signal : 0;
}

// Limits a localizer to a wedge of about 3 degrees above the ground. EAX holds the
// signal.
// Retail is hand-written assembly.
// Original: FE.DLL 0x20734f3b
// FUNCTION: FE 0x20734f3b
static int LimitLocalizer(int signal)
{
    const int distance = g_stationOffset.distance;
    const int height = g_stationOffset.height;

    if ((unsigned)distance > 0x12aff || (unsigned)height > 0xbe8)
        return 0;
    int limit = (int)((unsigned __int64)(unsigned)distance * 0xd6a98a2 >> 32) + 0x55b;
    if (height > limit)
        return 0;
    limit -= 0x8ed;
    if (limit < 0 || height >= limit)
        return signal;
    // Below the wedge the signal is only good far away and well above the ground.
    if (distance < 0x5ae0 || height < 0x131)
        return 0;
    return signal;
}

// Reconstruction helper. Direction from the current station to the station of the
// result, 0 to 0xffef.
static int GetDirectionToResult()
{
    const StationPosition& other = (const StationPosition&)g_vorResult;
    const StationPosition& station = g_stationPosition;
    const unsigned __int64 difference =
        ((unsigned __int64)other.longitude << 16 | other.longitudeFraction) -
        ((unsigned __int64)station.longitude << 16 | station.longitudeFraction);
    ANGL48 longitude;
    SIF48 latitude, meters;

    longitude.lo = (unsigned short)difference;
    longitude.hi = (unsigned long)(difference >> 16);
    latitude.f = station.latitudeFraction;
    latitude.i = station.latitude;
    ImportTable.utilities.link->longitudeToMeters(&longitude, &latitude, &meters);

    const double east = (double)((__int64)meters.i << 16 | meters.f);
    const double north = (double)(((__int64)other.latitude << 16 | other.latitudeFraction) -
        ((__int64)station.latitude << 16 | station.latitudeFraction));
    // Retail rounds to the nearest integer with fistp.
    int direction = (int)floor(atan2(east, north) * g_angleScale + 0.5);
    if (direction < 0)
        direction += FULL_CIRCLE;
    return direction;
}

// Reconstruction helper. Decides between the localizer in g_record and the one in
// g_vorResult, both have the same frequency.
static bool PreferLocalizer(unsigned short signal)
{
    GLOBAL* state = ImportTable.global.state;

    state->loc_conflict = 1;
    if (state->loc_select == LOCALIZER_KEEP_FIRST)
        return false;
    if (state->loc_select > LOCALIZER_KEEP_FIRST)
        return true;

    // If the other station lies ahead in the direction of the localizer the stronger
    // one of both counts, otherwise the weaker one. The difference is not normalized
    // to half a circle.
    int difference = GetDirectionToResult() - ((const VorRecord&)g_record).localizerDirection;
    if (difference < 0)
        difference = -difference;
    if (difference >= QUARTER_CIRCLE)
        return signal <= g_vorResult.signal;
    return g_vorResult.signal <= signal;
}

// Reconstruction helper. Copies the station in g_record to the result.
static void StoreVorResult(unsigned short signal)
{
    const VorRecord& station = (const VorRecord&)g_record;

    g_vorResult.signal = signal;
    memcpy(g_vorResult.position, &g_stationPosition, sizeof(g_vorResult.position));
    g_vorResult.frequency = station.frequency;
    g_vorResult.flags = station.flags;
    g_vorResult.range = station.range;
    memcpy(&g_vorResult.localizerDirection, &station.localizerDirection,
        offsetof(VorResult, dmeFlags) - offsetof(VorResult, localizerDirection));
    memcpy(&g_vorResult.dmeFlags, g_dmeData, sizeof(g_dmeData));
}

// Compares the station in g_record with the result and moves g_recordPosition behind
// the record.
// Retail is hand-written assembly.
// Original: FE.DLL 0x20734fb9
// FUNCTION: FE 0x20734fb9
static void ConsiderVorStation()
{
    const VorRecord& station = (const VorRecord&)g_record;
    const bool ils = (station.flags & STATION_ILS) != 0;
    unsigned char range = station.range;

    // An ILS reaches 3.5 times as far as its range. Both products are cut off, the
    // first at 8 and the second at 16 bits.
    if (ils)
        range = (unsigned char)((unsigned short)((unsigned char)(range * 2) * 0xe1 * 2) >> 8);
    const StationPosition* point = DecodeStationPosition(station.position, range);
    ReadDmeData();

    unsigned signal = GetStationSignal(point, 2, !ils);
    if (ils) {
        if (signal >= MIN_ILS_SIGNAL) {
            // The first localizer replaces the result even if it is out of its limits.
            signal = LimitLocalizer(signal);
            if (g_vorResult.signal < MIN_ILS_SIGNAL ||
                ((unsigned short)signal && PreferLocalizer((unsigned short)signal)))
                StoreVorResult((unsigned short)signal);
        }
        g_recordPosition += ILS_RECORD_SIZE;
    } else {
        if (signal >= MIN_VOR_SIGNAL) {
            signal = LimitVorRange((unsigned short)signal, point->range);
            if (signal > g_vorResult.signal)
                StoreVorResult((unsigned short)signal);
        }
        g_recordPosition += VOR_RECORD_SIZE;
    }
}

// Retail is hand-written assembly.
// Original: FE.DLL 0x207351d6
// FUNCTION: FE 0x207351d6
static void ReadDmeData()
{
    const VorRecord& station = (const VorRecord&)g_record;
    const DmeRecord& dme = (const DmeRecord&)((const unsigned char*)&g_record)
        [station.flags & STATION_ILS ? ILS_RECORD_SIZE : VOR_RECORD_SIZE];

    // The position keeps its old value, the flags tell whether it counts.
    *(unsigned short*)g_dmeData = 0;
    if (dme.type == 0x14 && dme.mark == 0x1234)
        memcpy(g_dmeData, &dme.flags, sizeof(g_dmeData));
}

// Index of a frequency in steps of 50 kHz from 108.00 MHz. The frequency is packed
// BCD without the hundreds of megahertz. BX holds it, AX returns the index.
// Retail is hand-written assembly.
// Original: FE.DLL 0x2073521c
// FUNCTION: FE 0x2073521c
static unsigned char GetFrequencyIndex(unsigned short frequency)
{
    const unsigned short value = (unsigned short)((frequency >> 12) * 1000 + (frequency >> 8 & 0xf) * 100 +
        (frequency >> 4 & 0xf) * 10 + (frequency & 0xf));

    g_frequencyIndex = (unsigned char)((unsigned short)(value - 800) / 5);
    return g_frequencyIndex;
}
