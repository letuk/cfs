#include "navigation.h"

// FE.DLL scenery records returned by the area enumeration (+0x20).
enum { SCENERY_TIME_ZONE = 100 };
struct MarkerRecord {
    unsigned char type; // MarkerType
    unsigned char size;
    LLA2416 position;
    unsigned char direction; // 256 units per turn.
};
struct TimeZoneRecord {
    unsigned char type;
    unsigned char size;
    unsigned char bounds[12];
    short offset; // Minutes from local standard time to UTC.
    unsigned char level; // The record with the highest level wins.
    signed char daylightRule; // 1-based index into g_daylightRules, 0 for none.
};
typedef char CheckSceneryRecords[offsetof(MarkerRecord, direction) == 10 &&
    offsetof(TimeZoneRecord, offset) == 14 && offsetof(TimeZoneRecord, daylightRule) == 17 ? 1 : -1];

struct DaylightRule {
    short firstDay; // Day of the year.
    short endDay;
    short minutes;
};

struct ClockTime {
    unsigned char hour;
    unsigned char minute;
};

void TuneVorStation(unsigned short frequency, const FieldTransfer* fields, int count);
void RefreshTimeZone();
ClockTime SplitDayMinutes(short minutes);

// The tables up to 0x20943ebe lie between the functions in retail.
// GLOBAL: MAIN 0x20943c00
DaylightRule g_daylightRules[5] = {
    { 94, 304, 60 }, { 94, 304, 60 }, { 87, 297, 60 }, { 87, 269, 60 }, { 87, 269, 60 }
};

// GLOBAL: MAIN 0x20943c1e
FieldTransfer g_adfFields[4] = {
    { 3, FIELD_FIXED48, FIELD_FIXED48_TARGET, &g_adf.lla },
    { 1, FIELD_WORD, FIELD_WORD_TARGET, &g_adf.signal_strength },
    { 5, FIELD_BYTE, FIELD_BYTE, g_adf.ident },
    { 24, FIELD_BYTE, FIELD_BYTE, g_adf.name }
};

// GLOBAL: MAIN 0x20943c9e
FieldTransfer g_nav1Fields[12] = {
    { 3, FIELD_FIXED48, FIELD_FIXED48_TARGET, &g_nav1.lla },
    { 1, FIELD_WORD, FIELD_WORD_TARGET, &g_nav1.signal_strength },
    { 1, FIELD_WORD, FIELD_WORD_TARGET, &g_nav1.magvar },
    { 1, FIELD_BYTE, FIELD_BYTE, &g_nav1.code },
    { 1, FIELD_WORD, FIELD_WORD_TARGET, &g_nav1.range },
    { 1, FIELD_WORD, FIELD_WORD_TARGET, &g_nav1.localizer_direction },
    { 5, FIELD_BYTE, FIELD_BYTE, g_nav1.ident },
    { 24, FIELD_BYTE, FIELD_BYTE, g_nav1.vor_name },
    { 8, FIELD_BYTE, FIELD_BYTE, &g_nav1.ils_gs_lla },
    { 1, FIELD_WORD, FIELD_WORD_TARGET, &g_nav1.ils_gs_slope },
    { 1, FIELD_WORD, FIELD_WORD_TARGET, &g_nav1.dme_flags },
    { 8, FIELD_BYTE, FIELD_BYTE, &g_nav1.dme_lla }
};

// GLOBAL: MAIN 0x20943d5e
FieldTransfer g_nav2Fields[12] = {
    { 3, FIELD_FIXED48, FIELD_FIXED48_TARGET, &g_nav2.lla },
    { 1, FIELD_WORD, FIELD_WORD_TARGET, &g_nav2.signal_strength },
    { 1, FIELD_WORD, FIELD_WORD_TARGET, &g_nav2.magvar },
    { 1, FIELD_BYTE, FIELD_BYTE, &g_nav2.code },
    { 1, FIELD_WORD, FIELD_WORD_TARGET, &g_nav2.range },
    { 1, FIELD_WORD, FIELD_WORD_TARGET, &g_nav2.localizer_direction },
    { 5, FIELD_BYTE, FIELD_BYTE, g_nav2.ident },
    { 24, FIELD_BYTE, FIELD_BYTE, g_nav2.vor_name },
    { 8, FIELD_BYTE, FIELD_BYTE, &g_nav2.ils_gs_lla },
    { 1, FIELD_WORD, FIELD_WORD_TARGET, &g_nav2.ils_gs_slope },
    { 1, FIELD_WORD, FIELD_WORD_TARGET, &g_nav2.dme_flags },
    { 8, FIELD_BYTE, FIELD_BYTE, &g_nav2.dme_lla }
};

// GLOBAL: MAIN 0x20950cb4
unsigned char g_adfRecord[100];
// GLOBAL: MAIN 0x20950d18
unsigned char g_vorRecord[400];

// Channels of the Morse identification in SOUND.DLL.
enum { IDENT_NAV1, IDENT_NAV2, IDENT_DME1, IDENT_DME2, IDENT_ADF, IDENT_COUNT };

// GLOBAL: MAIN 0x2095108d
StationIdent g_stationIdents[IDENT_COUNT] = {
    { IDENT_NAV1, 0, g_nav1.ident },
    { IDENT_NAV2, 0, g_nav2.ident },
    { IDENT_DME1, 0, g_nav1.ident },
    { IDENT_DME2, 0, g_nav2.ident },
    { IDENT_ADF, 0, g_adf.ident }
};

// GLOBAL: MAIN 0x209510e6
short g_timeZoneOffset;
// GLOBAL: MAIN 0x209510e8
unsigned char g_timeZoneLevel;
// GLOBAL: MAIN 0x209510e9
signed char g_daylightRule;

// GLOBAL: MAIN 0x209510ea
SearchArea g_vorArea = { 0, 0, 0, 9000, 300, SearchVorStations };
// GLOBAL: MAIN 0x20951102
SearchArea g_adfArea = { 0, 0, 0, 6000, 1000, SearchAdfStation };
// GLOBAL: MAIN 0x2095111a
SearchArea g_comArea = { 0, 0, 0, 10000, 1500, SearchCommunicationStation };
// GLOBAL: MAIN 0x20951132
SearchArea g_magvarArea = { 0, 0, 0, 8000, 20000, UpdateMagneticVariation };
// GLOBAL: MAIN 0x2095114a
SearchArea g_timeZoneArea = { 0, 0, 0, 20000, 30000, RefreshTimeZone };
// GLOBAL: MAIN 0x20951162
SearchArea g_markerArea = { 0, 0, 0, 5000, 20000, SearchMarkerBeacons };

// GLOBAL: MAIN 0x2095117a
TimeZoneRecord* g_timeZoneRecord;
// GLOBAL: MAIN 0x2095117e
int g_timeZoneRecordSize;
// GLOBAL: MAIN 0x20951182
MarkerBeacon g_markers[MAX_MARKERS + 1];
// GLOBAL: MAIN 0x209514c2
MarkerBeacon* g_nextMarker;
// GLOBAL: MAIN 0x209514c6
MarkerRecord* g_markerRecord;
// GLOBAL: MAIN 0x209514ca
int g_markerRecordSize;
// GLOBAL: MAIN 0x209514d0
int g_timeZoneFound;
// GLOBAL: MAIN 0x209514d4
int g_timeZoneKnown;

// Original: MAIN.DLL 0x209440e4
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x209440e4
void RecordSearchPosition(SearchArea* area)
{
    GLOBAL* state = ImportTable.global.state;

    area->latitude = state->plane0time.lla.lat.i;
    area->longitude = state->plane0time.lla.lon.hi;
    area->altitude = state->plane0time.lla.alt.i;
}

// Original: MAIN.DLL 0x20944114
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x20944114
void SearchVorStations()
{
    GLOBAL* state = ImportTable.global.state;

    state->get_vor &= ~3;
    RecordSearchPosition(&g_vorArea);
    state->loc_conflict = 0;
    g_nav1.code = 0;
    g_nav1.signal_strength = 0;
    g_nav2.code = 0;
    g_nav2.signal_strength = 0;

    TuneVorStation(state->nav1_freq, g_nav1Fields, 12);
    // FE.DLL updates the conflict state. Only the NAV1 result counts.
    int conflict = state->loc_conflict;
    TuneVorStation(state->nav2_freq, g_nav2Fields, 12);
    state->loc_conflict = conflict;

    g_stationIdents[IDENT_NAV1].signalStrength = g_nav1.signal_strength;
    g_stationIdents[IDENT_DME1].signalStrength = g_nav1.signal_strength;
    ImportTable.sound.link->control(SOUND_STATION_IDENT, &g_stationIdents[IDENT_NAV1]);
    if (g_nav1.code & (VOR_HAS_DME | VOR_GLIDE_SLOPE_DME))
        ImportTable.sound.link->control(SOUND_STATION_IDENT, &g_stationIdents[IDENT_DME1]);

    g_stationIdents[IDENT_NAV2].signalStrength = g_nav2.signal_strength;
    g_stationIdents[IDENT_DME2].signalStrength = g_nav2.signal_strength;
    ImportTable.sound.link->control(SOUND_STATION_IDENT, &g_stationIdents[IDENT_NAV2]);
    if (g_nav2.code & (VOR_HAS_DME | VOR_GLIDE_SLOPE_DME))
        ImportTable.sound.link->control(SOUND_STATION_IDENT, &g_stationIdents[IDENT_DME2]);
}

// Reads the station tuned at the frequency into a receiver record. The record
// keeps its previous contents when no station is in range.
//
// Original: MAIN.DLL 0x20944278
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x20944278
void TuneVorStation(unsigned short frequency, const FieldTransfer* fields, int count)
{
    GLOBAL* state = ImportTable.global.state;

    if (ImportTable.facilities.link->findVorStation(frequency, &state->plane0time.lla, g_vorRecord))
        ImportTable.utilities.link->transferFields(g_vorRecord, fields, count);
}

// Original: MAIN.DLL 0x209442eb
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x209442eb
void SearchAdfStation()
{
    GLOBAL* state = ImportTable.global.state;

    state->get_adf &= 0x7c;
    RecordSearchPosition(&g_adfArea);
    if (!ImportTable.facilities.link->findNdbStation(state->adf_freq, PackAdfExtension(state->adf_ext_freq),
                                             &state->plane0time.lla, g_adfRecord)) {
        // The Morse code of the previous station is not stopped here.
        g_adf.signal_strength = 0;
        return;
    }
    ImportTable.utilities.link->transferFields(g_adfRecord, g_adfFields, 4);
    g_stationIdents[IDENT_ADF].signalStrength = g_adf.signal_strength;
    ImportTable.sound.link->control(SOUND_STATION_IDENT, &g_stationIdents[IDENT_ADF]);
}

// Collects the marker beacons in the scenery around the aircraft.
//
// Original: MAIN.DLL 0x209443c2
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x209443c2
void SearchMarkerBeacons()
{
    GLOBAL* state = ImportTable.global.state;

    RecordSearchPosition(&g_markerArea);
    ImportTable.facilities.link->setSearchBounds(&state->plane0time.lla, 7500, &state->far_scan_bound);
    g_markers[0].type = MARKER_NONE;
    g_nextMarker = g_markers;
    // The first call starts the enumeration with 0, the others continue it with 1.
    for (unsigned short next = 0;
         (short)ImportTable.facilities.link->nextSceneryRecord(next, (void**)&g_markerRecord, &g_markerRecordSize);
         next = 1) {
        signed char type = (signed char)g_markerRecord->type;
        if (type < MARKER_INNER || type > MARKER_OUTER || g_nextMarker >= &g_markers[MAX_MARKERS])
            continue;
        g_nextMarker->type = g_markerRecord->type;
        g_nextMarker->direction = g_markerRecord->direction;
        g_nextMarker[1].type = MARKER_NONE;
        ImportTable.utilities.link->convertPosition24(&g_markerRecord->position, &g_nextMarker->position);
        ++g_nextMarker;
    }
}

// Reconstruction helper. Retail stores only the low byte of the UTC values.
static inline void SetLowByte(unsigned long& value, unsigned char low)
{
    value = (value & ~0xffUL) | low;
}

// Determines the time zone at the aircraft and converts the clock. UTC is the
// reference unless the local time was set or no time zone was known before.
//
// Original: MAIN.DLL 0x209444ca
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x209444ca
void UpdateTimeZone(int localTimeChanged, unsigned short day)
{
    GLOBAL* state = ImportTable.global.state;

    g_timeZoneFound = 0;
    // Default zone from the longitude: 1365 BAM16 are half an hour (7.5 degrees).
    unsigned short halfHours = (unsigned short)((state->plane0time.lla.lon.hi >> 16) / 1365);
    if (halfHours >= 23)
        halfHours -= 48;
    g_timeZoneOffset = (short)(((short)-halfHours >> 1) * 60);
    g_timeZoneLevel = 0;
    g_daylightRule = 0;
    state->dst_active_flag = 0;

    RecordSearchPosition(&g_timeZoneArea);
    ImportTable.facilities.link->setSearchBounds(&state->plane0time.lla, 5, &state->far_scan_bound);
    for (unsigned short next = 0;
         ImportTable.facilities.link->nextSceneryRecord(next, (void**)&g_timeZoneRecord, &g_timeZoneRecordSize);
         next = 1) {
        if (g_timeZoneRecord->type != SCENERY_TIME_ZONE)
            continue;
        g_timeZoneFound = 1;
        if (g_timeZoneRecord->level <= g_timeZoneLevel)
            continue;
        g_timeZoneOffset = g_timeZoneRecord->offset;
        g_timeZoneLevel = g_timeZoneRecord->level;
        g_daylightRule = g_timeZoneRecord->daylightRule;
    }

    state->dst_active_flag = 0;
    if (g_daylightRule > 0 && g_daylightRule <= 5) {
        const DaylightRule* rule = &g_daylightRules[g_daylightRule - 1];
        if ((short)day >= rule->firstDay && (short)day < rule->endDay) {
            state->dst_active_flag = 1;
            g_timeZoneOffset -= rule->minutes;
        }
    }
    state->time_zone_ofs = g_timeZoneOffset;

    if (g_timeZoneKnown && !localTimeChanged) {
        ClockTime local = SplitDayMinutes((short)((unsigned char)state->zulu_hour * 60 +
                                                  (unsigned char)state->zulu_minute - state->time_zone_ofs));
        state->clock_minute = local.minute;
        state->clock_hour = local.hour;
    } else {
        ClockTime zulu = SplitDayMinutes((short)(state->clock_hour * 60 + state->clock_minute +
                                                 state->time_zone_ofs));
        SetLowByte(state->zulu_minute, zulu.minute);
        SetLowByte(state->zulu_hour, zulu.hour);
    }
    if (g_timeZoneFound)
        g_timeZoneKnown = 1;
}

// Update callback of g_timeZoneArea.
//
// Original: MAIN.DLL 0x209446d2
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x209446d2
void RefreshTimeZone()
{
    UpdateTimeZone(0, ImportTable.global.state->zulu_day);
}

// Splits a time of day in minutes after moving it into the current day. Retail
// takes the 60 in BL and returns the hour in AL and the minute in AH.
//
// Original: MAIN.DLL 0x209446ea
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x209446ea
ClockTime SplitDayMinutes(short minutes)
{
    if (minutes < 0)
        minutes += 24 * 60;
    if (minutes >= 24 * 60)
        minutes -= 24 * 60;

    ClockTime time;
    time.hour = (unsigned char)((unsigned short)minutes / 60);
    time.minute = (unsigned char)((unsigned short)minutes % 60);
    return time;
}

// Original: MAIN.DLL 0x2094470f
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x2094470f
void UpdateMagneticVariation()
{
    GLOBAL* state = ImportTable.global.state;

    state->get_magvar = 0;
    RecordSearchPosition(&g_magvarArea);
    state->magvar = (unsigned short)ImportTable.facilities.link->getMagneticVariation(&state->plane0time.lla);
}

// Announces the communication station at the tuned frequency.
//
// Original: MAIN.DLL 0x20944760
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x20944760
void SearchCommunicationStation()
{
    GLOBAL* state = ImportTable.global.state;
    void* record;

    state->get_com = 0;
    RecordSearchPosition(&g_comArea);
    if (ImportTable.facilities.link->findComStation(state->com_freq, &state->plane0time.lla, &record))
        ImportTable.events.link->post(30, 4, (unsigned)record);
}

// Runs the update callback when the aircraft has left the area.
//
// Original: MAIN.DLL 0x209447f1
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x209447f1
void CheckSearchArea(SearchArea* area)
{
    GLOBAL* state = ImportTable.global.state;

    long distance = area->latitude - state->plane0time.lla.lat.i;
    if (distance < 0)
        distance = -distance;
    if (distance - area->horizontalRange < 0) {
        ANGL48 longitude;
        longitude.hi = area->longitude - state->plane0time.lla.lon.hi;
        longitude.lo = 0;
        distance = LongitudeToMeters(&longitude, &state->plane0time.lla.lat);
        if (distance < 0)
            distance = -distance;
        if (distance - area->horizontalRange < 0) {
            distance = area->altitude - state->plane0time.lla.alt.i;
            if (distance < 0)
                distance = -distance;
            if (distance - area->verticalRange < 0)
                return;
        }
    }
    area->update();
}
