#include "navigation.h"

// Height above the last tested marker beacon in meters.
// GLOBAL: MAIN 0x20950f92
unsigned short g_markerHeight;

// Turns the ADF needle to the relative bearing of the station.
//
// Original: MAIN.DLL 0x2094572e
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x2094572e
void UpdateAdfNeedle()
{
    GLOBAL* state = ImportTable.global.state;
    BAM16 bearing;
    int distance;

    if (g_adf.signal_strength == 0 || (state->get_adf & 0x40))
        return;
    ComputeBearing(&g_adf.lla, &state->plane0time.lla, &bearing, &distance);
    // The heading is a 32-bit binary angle. Its low word takes part in the borrow.
    unsigned relative = ((unsigned)bearing << 16) - state->plane0time.pbh.heading;
    state->adf_needle = (short)((relative >> 16) + 0x8000);
}

// Reconstruction helper for the three marker changes at 0x209458f1, 0x20945940
// and 0x2094598f, and for switching all markers off at 0x209457c5.
static inline void SetMarkers(int inner, int middle, int outer, int sound)
{
    GLOBAL* state = ImportTable.global.state;

    state->marker_beacon_inner = (unsigned short)inner;
    state->marker_beacon_middle = (unsigned short)middle;
    state->marker_beacon_outer = (unsigned short)outer;
    ImportTable.sound.link->control(sound, 0);
}

// Lights the first marker beacon whose cone contains the aircraft.
//
// Original: MAIN.DLL 0x20945784
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x20945784
void UpdateMarkerBeacons()
{
    GLOBAL* state = ImportTable.global.state;
    int active = state->marker_beacon_inner | state->marker_beacon_middle | state->marker_beacon_outer;

    for (const MarkerBeacon* beacon = g_markers;
         state->aircraft_markers_available && beacon->type != MARKER_NONE; ++beacon) {
        long height = state->plane0time.lla.alt.i - beacon->position.alt.i;
        g_markerHeight = (unsigned short)height;
        if (height < 0 || height >= 3048)
            continue;

        // The horizontal distance results from the altitude of the aircraft.
        LATLONALT position;
        position.lat.f = beacon->position.lat.f;
        position.lat.i = beacon->position.lat.i;
        position.lon.lo = beacon->position.lon.lo;
        position.lon.hi = beacon->position.lon.hi;
        position.alt.f = state->plane0time.lla.alt.f;
        position.alt.i = state->plane0time.lla.alt.i;
        BAM16 bearing;
        int distance;
        ComputeBearing(&position, &state->plane0time.lla, &bearing, &distance);

        // The cone is wider across the approach course than along it. Its radius is
        // height * (307 + 230 * |cosine|) / 256. The cosine has 15 fraction bits.
        short sine, cosine;
        BAM16 angle = (BAM16)(bearing - (beacon->direction << 8) + 0x4000);
        ImportTable.utilities.link->sinCos(angle, &sine, &cosine);
        unsigned short across = (unsigned short)(cosine < 0 ? -cosine : cosine);
        unsigned short spread = (unsigned short)((460u * across >> 16) + 307);
        unsigned short radius = (unsigned short)((unsigned)spread * g_markerHeight >> 8);
        // Only the low word of the distance is compared.
        if ((short)(distance - radius) >= 0)
            continue;

        if ((signed char)beacon->type < MARKER_MIDDLE) {
            if (!state->marker_beacon_inner)
                SetMarkers(1, 0, 0, SOUND_INNER_MARKER);
        } else if ((signed char)beacon->type == MARKER_MIDDLE) {
            if (!state->marker_beacon_middle)
                SetMarkers(0, 1, 0, SOUND_MIDDLE_MARKER);
        } else {
            if (!state->marker_beacon_outer)
                SetMarkers(0, 0, 1, SOUND_OUTER_MARKER);
        }
        return;
    }
    if (active)
        SetMarkers(0, 0, 0, SOUND_MARKERS_OFF);
}
