#ifndef MAIN_NAVIGATION_H
#define MAIN_NAVIGATION_H

#include <fs6/navigation.h>
#include "module/events.h"
#include "module/functions.h"

#ifdef __cplusplus
extern "C" {
#endif

// Units and fixed-point formats of the navigation radios:
// - Positions are LATLONALT. Latitude and altitude are meters with 16 fraction
//   bits (SIF48). Longitude is a 48-bit binary angle (ANGL48).
// - Directions are BAM16, 16-bit binary angles with 65536 units per turn.
//   They wrap around and convert to a signed deviation by subtraction.
// - Q16 values have 16 fraction bits.
// - Slopes are Q17, the ratio of height to distance with 17 fraction bits.
typedef unsigned short BAM16;

// VOR_INFO_STRUCTURE::code.
typedef enum VorCode {
    VOR_HAS_DME = 0x01,
    VOR_NO_SIGNAL = 0x08,
    VOR_GLIDE_SLOPE_DME = 0x10, // The DME transmitter stands at the glide slope.
    VOR_FRONT_COURSE_ONLY = 0x20,
    VOR_GLIDE_SLOPE = 0x40,
    VOR_LOCALIZER = 0x80
} VorCode;

// GLOBAL::vor1_back_course_flags and vor2_back_course_flags.
typedef enum CourseFlags {
    COURSE_BACK_COURSE = 0x01,
    COURSE_LOCALIZER = 0x02,
    COURSE_FROM = 0x04,
    COURSE_STATION_ACTIVE = 0x80
} CourseFlags;

// GLOBAL::vor1_tf_flag and vor2_tf_flag.
typedef enum ToFromFlag { TO_FROM_OFF, TO_FROM_TO, TO_FROM_FROM } ToFromFlag;

// SOUND.DLL events.
typedef enum NavigationSound {
    SOUND_OUTER_MARKER = 14,
    SOUND_MIDDLE_MARKER = 15,
    SOUND_INNER_MARKER = 16,
    SOUND_MARKERS_OFF = 17,
    SOUND_STATION_IDENT = 22
} NavigationSound;

// Receiver record of the ADF. VOR_ADF_INFO points to it. The layout follows the
// transfer table at 0x20943c1e and the 60-byte copy at 0x20945bae.
typedef struct ADF_INFO_STRUCTURE {
    LATLONALT lla;
    unsigned short signal_strength;
    char ident[6];
    char name[25];
} ADF_INFO_STRUCTURE;
typedef char CheckAdfInfo[offsetof(ADF_INFO_STRUCTURE, signal_strength) == 0x18 &&
    offsetof(ADF_INFO_STRUCTURE, ident) == 0x1a && offsetof(ADF_INFO_STRUCTURE, name) == 0x20 &&
    sizeof(ADF_INFO_STRUCTURE) == 0x3c ? 1 : -1];

// Instruction for UTIL.DLL +0x78, which unpacks a scenery record field by field.
typedef enum FieldType {
    FIELD_BYTE = 0,
    FIELD_WORD = 1,
    FIELD_WORD_TARGET = 2,
    FIELD_FIXED48 = 3,
    FIELD_FIXED48_TARGET = 6
} FieldType;
typedef struct FieldTransfer {
    int count;
    int sourceType;
    int targetType;
    void* target;
} FieldTransfer;

// Position of the last search and the box around it. The search runs again when
// the aircraft leaves the box. All lengths are meters.
typedef struct SearchArea {
    long latitude;
    unsigned long longitude;
    long altitude;
    long horizontalRange;
    long verticalRange;
    void (*update)(void);
} SearchArea;
typedef char CheckSearchAreaSize[sizeof(SearchArea) == 0x18 ? 1 : -1];

// Argument of SOUND_STATION_IDENT. Zero signal strength stops the Morse code.
typedef struct StationIdent {
    int channel;
    unsigned short signalStrength;
    const char* ident;
} StationIdent;
typedef char CheckStationIdent[sizeof(StationIdent) == 0xc ? 1 : -1];

typedef enum MarkerType { MARKER_NONE = 0, MARKER_INNER = 4, MARKER_MIDDLE = 5, MARKER_OUTER = 6 } MarkerType;
typedef struct MarkerBeacon {
    int type; // MARKER_NONE ends the list. Retail clears only the low byte.
    LATLONALT position;
    int direction; // 256 units per turn.
} MarkerBeacon;
typedef char CheckMarkerBeacon[offsetof(MarkerBeacon, direction) == 0x1c &&
    sizeof(MarkerBeacon) == 0x20 ? 1 : -1];
enum { MAX_MARKERS = 25 };

// Offset of the aircraft from a station in meters.
typedef struct StationOffset {
    int east;
    int up;
    int north;
} StationOffset;

// The functions and variables below are in radio_navigation.asm. The C++ version of the
// functions is in reference/navigation.

// Receivers
extern VOR_INFO_STRUCTURE g_nav1;
extern VOR_INFO_STRUCTURE g_nav2;
extern ADF_INFO_STRUCTURE g_adf;

// Station search
extern MarkerBeacon g_markers[MAX_MARKERS + 1];
extern SearchArea g_vorArea;
extern SearchArea g_adfArea;
extern SearchArea g_comArea;
extern SearchArea g_magvarArea;
extern SearchArea g_timeZoneArea;
extern SearchArea g_markerArea;
void SearchVorStations(void); // 0x20944114
void SearchAdfStation(void); // 0x209442eb
void SearchMarkerBeacons(void); // 0x209443c2
void UpdateMagneticVariation(void); // 0x2094470f
void SearchCommunicationStation(void); // 0x20944760

// Instruments
extern short g_nav1Deviation;
extern short g_nav2Deviation;
void UpdateNav1(void); // 0x20944883
void UpdateNav2(void); // 0x20944dd2

// Geometry
extern int g_stationDistance;
unsigned short GetStationSlope(const LATLONALT* station, const LATLONALT* aircraft); // 0x2094528f
unsigned MeasureStationOffset(const LATLONALT* station, const LATLONALT* aircraft, StationOffset* offset); // 0x20945372

// Reception
void CheckVorReception(int distance, VOR_INFO_STRUCTURE* station, int height); // 0x209454f7

// ADF and marker beacons
void UpdateAdfNeedle(void); // 0x2094572e
void UpdateMarkerBeacons(void); // 0x20945784

// Queries of other modules
void UpdateDmeDistance(unsigned short flags, const LLA2416* transmitter); // 0x20945bf2

// Reconstruction helper for the common code at 0x20944302 and 0x20945b0b. Packs
// the BCD digits for thousands and tenths of a kHz into one byte for FE.DLL.
static __inline unsigned char PackAdfExtension(unsigned short extension)
{
    return (unsigned char)((extension & 0x0f) | (extension >> 8 << 4));
}

// Reconstruction helper. Converts a longitude difference at the given latitude to meters.
static __inline long LongitudeToMeters(const ANGL48* longitude, const SIF48* latitude)
{
    SIF48 east;
    ImportTable.utilities.link->longitudeToMeters(longitude, latitude, &east);
    return east.i;
}

#ifdef __cplusplus
}
#endif

#endif
