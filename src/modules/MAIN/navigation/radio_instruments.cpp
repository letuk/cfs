#include <stdlib.h>
#include "navigation.h"

// Deviations that replace the course error. They move the needle to a fixed
// position instead of showing a direction.
enum { DEVIATION_NO_SIGNAL = -120, DEVIATION_NO_BACK_COURSE = -1000 };

const int DME_UPDATE_CALLS = 12; // Two seconds at 6 Hz.
const int DME_SPEED_UPDATES = 4; // The speed is the change over eight seconds.
const int RECEPTION_CHECK_CALLS = 64;
const unsigned METERS_PER_MILE = 1852;
const unsigned char DME_REDRAW = 150; // Never displayed. Forces a new readout.
const char DME_BLANK = ';'; // Fills the readouts without a signal.

// DME state. Distances are tenths of a nautical mile, speeds are knots, both -1
// without a signal. The digits hold the displayed distance.
// GLOBAL: MAIN 0x20950f3c
unsigned short g_dme1Off;
// GLOBAL: MAIN 0x20950f3e
unsigned short g_dme2Off;
// GLOBAL: MAIN 0x20950f44
unsigned char g_dme1Tenth;
// GLOBAL: MAIN 0x20950f45
unsigned char g_dme1Miles;
// GLOBAL: MAIN 0x20950f46
unsigned char g_dme2Tenth;
// GLOBAL: MAIN 0x20950f47
unsigned char g_dme2Miles;
// GLOBAL: MAIN 0x20950f48
int g_dme1Distance;
// GLOBAL: MAIN 0x20950f4c
int g_dme1Speed;
// GLOBAL: MAIN 0x20950f50
int g_dme2Distance;
// GLOBAL: MAIN 0x20950f54
int g_dme2Speed;

// GLOBAL: MAIN 0x20950f58
LATLONALT g_glideSlopePosition;

// GLOBAL: MAIN 0x209510c9
unsigned char g_nav1ToFrom;
// GLOBAL: MAIN 0x209510ca
unsigned char g_nav2ToFrom;
// GLOBAL: MAIN 0x209510cb
unsigned char g_tenthsPerMile = 10;
// GLOBAL: MAIN 0x209510cc
unsigned short g_degreesPerTurn = 360;
// Needle units per BAM16 in Q16. The full deflection of 127 units is 10 degrees
// on a VOR radial and 2.5 degrees on a localizer.
// GLOBAL: MAIN 0x209510ce
short g_vorNeedleScale = 0x1200;
// GLOBAL: MAIN 0x209510d0
short g_localizerNeedleScale = 0x4800;
// GLOBAL: MAIN 0x209510d4
unsigned short g_distanceUnitsPerMile = 10;
// GLOBAL: MAIN 0x209510d6
unsigned char g_dme1SpeedUpdate = 1;
// GLOBAL: MAIN 0x209510d7
unsigned char g_dme2SpeedUpdate = 1;
// GLOBAL: MAIN 0x209510d8
unsigned short g_dme2Update = 1;
// GLOBAL: MAIN 0x209510da
int g_dme1PreviousMeters;
// GLOBAL: MAIN 0x209510de
int g_dme2PreviousMeters;
// GLOBAL: MAIN 0x209510e2
short g_nav1Deviation;
// GLOBAL: MAIN 0x209510e4
short g_nav2Deviation;
// GLOBAL: MAIN 0x209514ce
unsigned char g_nav1ReceptionCheck;
// GLOBAL: MAIN 0x209514cf
unsigned char g_nav2ReceptionCheck;

void UpdateDme1();
void UpdateDme2();
void UpdateGlideSlope();
void SplitCourseDeviation(short difference, short* deviation, unsigned char* toFrom);
short ScaleDeviation(short deviation, unsigned char code);
int FormatThreeDigits(short value, char* text);

// Reconstruction helper. Converts the OBS setting from degrees to BAM16. Retail
// divides 32 by 16 bits. The quotient overflows for 360 degrees, and COMBATFS.EXE
// handles the exception and continues with the largest quotient.
static inline BAM16 CourseFromDegrees(unsigned short degrees)
{
    unsigned course = ((unsigned)degrees << 16) / g_degreesPerTurn;

    return (BAM16)(course > 0xffff ? 0xffff : course);
}

// Original: MAIN.DLL 0x20944883
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x20944883
void UpdateNav1()
{
    GLOBAL* state = ImportTable.global.state;
    LANDME_VARIABLES* landMe = &state->landme_vars;
    unsigned char toFrom;
    short deviation;

    state->vor1_back_course_flags = 0;
    if (g_nav1.signal_strength == 0) {
        toFrom = TO_FROM_OFF;
        deviation = DEVIATION_NO_SIGNAL;
        g_nav1.code |= VOR_NO_SIGNAL;
    } else {
        BAM16 bearing, course;
        int distance;

        g_nav1.code &= ~VOR_NO_SIGNAL;
        state->vor1_back_course_flags |= COURSE_STATION_ACTIVE;
        ComputeBearing(&g_nav1.lla, &state->plane0time.lla, &bearing, &distance);
        // Retail tests VOR_NO_SIGNAL again on the VOR path. It is always clear here.
        if (g_nav1.code & VOR_LOCALIZER) {
            state->vor1_back_course_flags |= COURSE_LOCALIZER;
            if (!(g_nav1.code & VOR_FRONT_COURSE_ONLY))
                state->vor1_back_course_flags |= COURSE_BACK_COURSE;
            if (state->land_me != 1) {
                ImportTable.utilities.link->convertPosition24(&g_nav1.ils_gs_lla, &landMe->beam_target);
                landMe->beam_direction = (BAM16)(g_nav1.localizer_direction + 0x8000);
                landMe->beam_incline = 0;
            }
            course = g_nav1.localizer_direction;
        } else {
            if (g_nav1ReceptionCheck == 0)
                CheckVorReception(distance, &g_nav1, state->plane0time.lla.alt.i - g_nav1.lla.alt.i);
            if (++g_nav1ReceptionCheck == RECEPTION_CHECK_CALLS)
                g_nav1ReceptionCheck = 0;
            bearing += g_nav1.magvar;
            course = CourseFromDegrees(state->vor1_obi);
            if (state->land_me != 1) {
                // The autopilot follows the radial. The altitude stays unchanged.
                landMe->beam_direction = (BAM16)(course + 0x8000);
                landMe->beam_target.lat.i = g_nav1.lla.lat.i;
                landMe->beam_target.lat.f = g_nav1.lla.lat.f;
                landMe->beam_target.lon.hi = g_nav1.lla.lon.hi;
                landMe->beam_target.lon.lo = g_nav1.lla.lon.lo;
            }
        }
        state->nav1_vorrad = bearing;
        SplitCourseDeviation((short)(bearing - course), &deviation, &toFrom);
        g_nav1ToFrom = toFrom;
        if (toFrom == TO_FROM_FROM)
            state->vor1_back_course_flags |= COURSE_FROM;
        if (state->vor1_back_course_flags & COURSE_LOCALIZER)
            toFrom = TO_FROM_TO;
    }

    state->vor1_tf_flag = toFrom;
    if ((g_nav1.code & VOR_LOCALIZER) && (g_nav1.code & VOR_FRONT_COURSE_ONLY) &&
        g_nav1ToFrom != TO_FROM_TO) {
        state->vor1_tf_flag = TO_FROM_OFF;
        deviation = DEVIATION_NO_BACK_COURSE;
    }
    g_nav1Deviation = deviation;
    state->vor1_needle = (unsigned char)ScaleDeviation(deviation, g_nav1.code);
    UpdateGlideSlope();
    UpdateDmeDistance(g_nav1.dme_flags, &g_nav1.dme_lla);
    if (--state->dme1_update == 0)
        UpdateDme1();
}

// Reconstruction helper for the code shared by 0x20944ad0 and 0x20944f83. Splits
// the distance into whole miles and tenths and returns it in tenths of a mile.
// The retail divisions work on 32 by 16 bits.
static inline int SplitDmeDistance(int meters, unsigned char* miles, unsigned char* tenth)
{
    unsigned short whole = (unsigned short)((unsigned)meters / METERS_PER_MILE);
    unsigned short fraction = (unsigned short)(((unsigned)meters % METERS_PER_MILE << 16) / METERS_PER_MILE); // Q16
    int distance = (unsigned short)(whole * g_distanceUnitsPerMile) +
        ((unsigned)fraction * g_distanceUnitsPerMile >> 16);

    if (whole >= 100)
        whole = 99;
    *miles = (unsigned char)whole;
    *tenth = (unsigned char)((fraction >> 8) * g_tenthsPerMile >> 8);
    return distance;
}

// Reconstruction helper for the shared readout "MM.T". The panel owns the point.
static inline void WriteDmeDistance(char* text, unsigned char miles, unsigned char tenth)
{
    char tens = (char)(miles / 10 + '0');
    char ones = (char)(miles % 10 + '0');
    char tenths = (char)(tenth + '0');

    if (text[0] != tens || text[1] != ones || text[3] != tenths) {
        text[3] = tenths;
        text[0] = tens;
        text[1] = ones;
    }
}

// Reconstruction helper for the shared speed calculation. sim_speed is 256 at
// normal speed. 127392 / 2^19 converts meters in eight seconds to knots.
static inline int DmeSpeed(int change, unsigned short simSpeed)
{
    unsigned rate = (unsigned)((unsigned __int64)(unsigned)abs(change) * 256 / simSpeed);
    return rate * 127392 >> 19;
}

// Reconstruction helper for the shared blank readouts. distance[2] is the point.
static inline void BlankDme(char* distance, char* speed)
{
    speed[0] = DME_BLANK;
    speed[1] = DME_BLANK;
    speed[2] = DME_BLANK;
    distance[0] = DME_BLANK;
    distance[1] = DME_BLANK;
    distance[3] = DME_BLANK;
}

// Original: MAIN.DLL 0x20944ad0
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x20944ad0
void UpdateDme1()
{
    GLOBAL* state = ImportTable.global.state;

    state->dme1_update = DME_UPDATE_CALLS;
    if (state->pp_nav || g_nav1.signal_strength == 0 || !(g_nav1.code & VOR_HAS_DME)) {
        if (g_dme1Off != 1) {
            g_dme1Off = 1;
            g_dme1Distance = -1;
            g_dme1Speed = -1;
            BlankDme(state->dme1_dst, state->dme1_spd);
        }
        return;
    }

    if (g_dme1Off & 1)
        g_dme1Miles = DME_REDRAW;
    g_dme1Off >>= 1;

    unsigned char miles, tenth;
    g_dme1Distance = SplitDmeDistance(g_stationDistance, &miles, &tenth);
    unsigned char previousMiles = g_dme1Miles;
    g_dme1Miles = miles;
    unsigned char previousTenth = g_dme1Tenth;
    g_dme1Tenth = tenth;
    // Retail combines the previous digits here, not the differences it has just
    // calculated. After a reading of 0.0 the text therefore stays unchanged once.
    if (previousTenth | previousMiles)
        WriteDmeDistance(state->dme1_dst, miles, tenth);

    if (--g_dme1SpeedUpdate == 0) {
        g_dme1SpeedUpdate = DME_SPEED_UPDATES;
        int change = g_dme1PreviousMeters - g_stationDistance;
        g_dme1PreviousMeters = g_stationDistance;
        g_dme1Speed = DmeSpeed(change, state->sim_speed);
        unsigned short speed = (unsigned short)g_dme1Speed;
        if (speed >= 999)
            speed = 999;
        FormatThreeDigits(speed, state->dme1_spd);
    }
}

// Original: MAIN.DLL 0x20944c70
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x20944c70
void UpdateGlideSlope()
{
    GLOBAL* state = ImportTable.global.state;
    unsigned char visible = 0;
    unsigned char needle = 0;

    if (g_nav1.signal_strength != 0 && (g_nav1.code & VOR_GLIDE_SLOPE) &&
        g_nav1ToFrom == TO_FROM_TO) {
        ImportTable.utilities.link->convertPosition24(&g_nav1.ils_gs_lla, &g_glideSlopePosition);
        if (state->land_me == 0) {
            LANDME_VARIABLES* landMe = &state->landme_vars;
            ImportTable.utilities.link->convertPosition24(&g_nav1.ils_gs_lla, &landMe->beam_target);
            landMe->beam_direction = (BAM16)(g_nav1.localizer_direction + 0x8000);
            // Q17 slope to BAM16. 5216 / 2^16 is 2^16 / (2 pi * 2^17).
            landMe->beam_incline = (BAM16)(-5216 * (short)g_nav1.ils_gs_slope >> 16);
        }

        short slope = (short)GetStationSlope(&g_glideSlopePosition, &state->plane0time.lla);
        BAM16 bearing;
        int distance;
        int dmeDistance = g_stationDistance;
        ComputeBearing(&g_glideSlopePosition, &state->plane0time.lla, &bearing, &distance);
        g_stationDistance = dmeDistance;

        // The transmitter covers the approach side, opposite to the landing direction.
        short offset = (short)(bearing - g_nav1.localizer_direction);
        if (offset < -16383 || offset > 16383) {
            visible = 1;
            // The full deflection of 120 units is an error of 0.7 degrees.
            slope -= g_nav1.ils_gs_slope;
            if (slope >= 1601)
                slope = 1601;
            if (slope <= -1601)
                slope = -1601;
            needle = (unsigned char)(slope * 4912 >> 16);
        }
    }
    state->vor1_gs_flag = visible;
    state->vor1_gs_needle = needle;
}

// NAV2 has no glide slope and does not guide the autopilot.
//
// Original: MAIN.DLL 0x20944dd2
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x20944dd2
void UpdateNav2()
{
    GLOBAL* state = ImportTable.global.state;
    unsigned char toFrom;
    short deviation;

    state->vor2_back_course_flags = 0;
    state->vor2_gs_flag = 0;
    if (g_nav2.signal_strength == 0) {
        toFrom = TO_FROM_OFF;
        deviation = DEVIATION_NO_SIGNAL;
        g_nav2.code |= VOR_NO_SIGNAL;
    } else {
        BAM16 bearing, course;
        int distance;

        g_nav2.code &= ~VOR_NO_SIGNAL;
        state->vor2_back_course_flags |= COURSE_STATION_ACTIVE;
        ComputeBearing(&g_nav2.lla, &state->plane0time.lla, &bearing, &distance);
        // Retail tests VOR_NO_SIGNAL again on the VOR path. It is always clear here.
        if (g_nav2.code & VOR_LOCALIZER) {
            state->vor2_back_course_flags |= COURSE_LOCALIZER;
            if (!(g_nav2.code & VOR_FRONT_COURSE_ONLY))
                state->vor2_back_course_flags |= COURSE_BACK_COURSE;
            course = g_nav2.localizer_direction;
        } else {
            if (g_nav2ReceptionCheck == 0)
                CheckVorReception(distance, &g_nav2, state->plane0time.lla.alt.i - g_nav2.lla.alt.i);
            if (++g_nav2ReceptionCheck == RECEPTION_CHECK_CALLS)
                g_nav2ReceptionCheck = 0;
            bearing += g_nav2.magvar;
            course = CourseFromDegrees(state->vor2_obi);
        }
        state->nav2_vorrad = bearing;
        SplitCourseDeviation((short)(bearing - course), &deviation, &toFrom);
        g_nav2ToFrom = toFrom;
        if (toFrom == TO_FROM_FROM)
            state->vor2_back_course_flags |= COURSE_FROM;
        if (g_nav2.code & VOR_LOCALIZER)
            toFrom = TO_FROM_TO;
    }

    state->vor2_tf_flag = toFrom;
    if ((g_nav2.code & VOR_LOCALIZER) && (g_nav2.code & VOR_FRONT_COURSE_ONLY) &&
        g_nav2ToFrom != TO_FROM_TO) {
        state->vor2_tf_flag = TO_FROM_OFF;
        deviation = DEVIATION_NO_BACK_COURSE;
    }
    g_nav2Deviation = deviation;
    state->vor2_needle = (unsigned char)ScaleDeviation(deviation, g_nav2.code);
    UpdateDmeDistance(g_nav2.dme_flags, &g_nav2.dme_lla);
    if (--g_dme2Update == 0)
        UpdateDme2();
}

// Original: MAIN.DLL 0x20944f83
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x20944f83
void UpdateDme2()
{
    GLOBAL* state = ImportTable.global.state;

    g_dme2Update = DME_UPDATE_CALLS;
    if (state->pp_nav || g_nav2.signal_strength == 0 || !(g_nav2.code & VOR_HAS_DME)) {
        if (g_dme2Off != 1) {
            ++g_dme2Off;
            g_dme2Distance = -1;
            g_dme2Speed = -1;
            BlankDme(state->dme2_dst, state->dme2_spd);
        }
        return;
    }

    if (g_dme2Off & 1)
        g_dme2Miles = DME_REDRAW;
    g_dme2Off >>= 1;

    unsigned char miles, tenth;
    g_dme2Distance = SplitDmeDistance(g_stationDistance, &miles, &tenth);
    unsigned char previousMiles = g_dme2Miles;
    g_dme2Miles = miles;
    unsigned char previousTenth = g_dme2Tenth;
    g_dme2Tenth = tenth;
    // As in UpdateDme1, the previous digits decide.
    if (previousTenth | previousMiles)
        WriteDmeDistance(state->dme2_dst, miles, tenth);

    if (--g_dme2SpeedUpdate == 0) {
        g_dme2SpeedUpdate = DME_SPEED_UPDATES;
        int change = g_dme2PreviousMeters - g_stationDistance;
        g_dme2PreviousMeters = g_stationDistance;
        g_dme2Speed = DmeSpeed(change, state->sim_speed);
        unsigned short speed = (unsigned short)g_dme2Speed;
        if (speed >= 999)
            speed = 999;
        FormatThreeDigits(speed, state->dme2_spd);
    }
}

// Splits the difference between radial and selected course into the TO/FROM side
// and the deviation from the course line. Between 80 and 100 degrees the side is
// undefined. The subtrahend 0x7fff instead of 0x8000 is retail behavior.
//
// Original: MAIN.DLL 0x20945120
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x20945120
void SplitCourseDeviation(short difference, short* deviation, unsigned char* toFrom)
{
    unsigned char side;

    if (difference >= -14563 && difference <= 14563) {
        side = TO_FROM_FROM;
    } else if (difference >= -18204 && difference <= 18204) {
        side = TO_FROM_OFF;
    } else {
        difference = (short)(difference < 0 ? -(difference + 0x7fff) : -(difference - 0x7fff));
        side = TO_FROM_TO;
    }
    *deviation = difference;
    *toFrom = side;
}

// Converts a BAM16 deviation to needle units. The needle moves toward the course.
//
// Original: MAIN.DLL 0x20945185
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x20945185
short ScaleDeviation(short deviation, unsigned char code)
{
    int product = deviation * (code & VOR_LOCALIZER ? g_localizerNeedleScale : g_vorNeedleScale);
    short needle = (short)((product + 0x8000) >> 16);

    if (needle > 127)
        return -127;
    if (needle < -127)
        needle = -127;
    return (short)-needle;
}

// Writes three decimal digits. The return value is meant to report a change.
//
// Original: MAIN.DLL 0x209451e4
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x209451e4
int FormatThreeDigits(short value, char* text)
{
    char digit = '0';
    while (value >= 100) {
        value -= 100;
        ++digit;
    }
    char changed = (char)(text[0] - digit);
    text[0] = digit;

    digit = '0';
    while (value >= 10) {
        value -= 10;
        ++digit;
    }
    changed |= text[1] - digit;
    text[1] = digit;

    // Retail compares the old last digit with the new tens digit.
    changed |= text[2] - digit;
    text[2] = (char)(value + '0');
    return changed != 0;
}
