#include "daylight.h"
#include "environment.h"

static unsigned short g_lastLatitude;
static unsigned short g_lastLongitude;
static SIF48 g_latitudeSpacing;
static ANGL48 g_longitudeSpacing;
static long g_seedDistance;
SIF48 g_cloudLatitudeStep;
ANGL48 g_cloudLongitudeStep;

static void SeedCloudGrid();
static void SetCloudSpacing(unsigned scale);
static unsigned long SnapLongitude(unsigned long longitude);
static long SnapLatitude(long latitude);
static unsigned long NearestSeed(unsigned long seed, unsigned long target, unsigned long spacing);
static bool ApproachingSeed(unsigned long seed, unsigned long target);

// Original: MAIN.DLL 0x209382db
// Retail is hand-written assembly.
void UpdateCloudSeeds(unsigned, unsigned)
{
    SeedCloudGrid();
    UpdateCumulusGrid();
}

// Original: MAIN.DLL 0x209382fa
// Retail is hand-written assembly.
static void SeedCloudGrid()
{
    GLOBAL* state = ImportTable.global.state;
    FacilityLinkage* facilities = ImportTable.facilities.link;
    short latitude = facilities->latitudeToCell(&state->plane0time.lat.i, 8);
    facilities->cellToLatitude(latitude, 8, &state->seed8_lat);
    unsigned short longitude = facilities->longitudeToCell(&state->plane0time.lon.hi, 8);
    facilities->cellToLongitude(longitude, 8, &state->seed8_lon);

    g_cloudLatitudeStep.i = 0x1000000;
    ImportTable.utilities.link->longitudeToMeters(&g_cloudLatitudeStep, &state->seed8_lat,
                                       &g_cloudLongitudeStep);
    state->seed8_scale = 0x1000000 / (long)g_cloudLongitudeStep.hi;
    state->seed8_alt.f = (unsigned short)((state->seed8_alt.f & 0x00ff) |
                                         ((unsigned long)state->ground_alt << 8));
    state->seed8_alt.i = (state->seed8_alt.i & 0xff000000) |
                        ((unsigned long)state->ground_alt >> 8);
    g_cumulusReady = 1;

    bool synchronize = (state->synchronize_clouds & 1) != 0;
    state->synchronize_clouds >>= 1;
    if (synchronize) {
        g_lowerCloud.lat.i = g_upperCloud.lat.i = state->seed8_lat.i;
        g_lowerCloud.lon.hi = g_upperCloud.lon.hi = state->seed8_lon.hi;
    }

    unsigned short previousLongitude = g_lastLongitude;
    g_lastLongitude = (unsigned short)(state->seed8_lon.hi >> 16);
    if (previousLongitude == g_lastLongitude) {
        unsigned short previousLatitude = g_lastLatitude;
        g_lastLatitude = (unsigned short)(state->seed8_lat.i >> 8);
        if (previousLatitude == g_lastLatitude)
            return;
    }

    SetCloudSpacing(600);
    g_lowerCloud.lon.hi = SnapLongitude(g_lowerCloud.lon.hi);
    g_lowerCloud.lat.i = SnapLatitude(g_lowerCloud.lat.i);
    SetCloudSpacing(800);
    g_upperCloud.lon.hi = SnapLongitude(g_upperCloud.lon.hi);
    g_upperCloud.lat.i = SnapLatitude(g_upperCloud.lat.i);
}

// Original: MAIN.DLL 0x209384e1
// Retail is hand-written assembly. EBX supplies the scale.
static void SetCloudSpacing(unsigned scale)
{
    g_latitudeSpacing.i = 0x1000000 / scale;
    ImportTable.utilities.link->metersToLongitude(&g_latitudeSpacing,
        &ImportTable.global.state->plane0time.lat, &g_longitudeSpacing);
}

// Original: MAIN.DLL 0x20938529
// Retail is hand-written assembly. EAX supplies the longitude.
static unsigned long SnapLongitude(unsigned long longitude)
{
    return NearestSeed(longitude, ImportTable.global.state->seed8_lon.hi, g_longitudeSpacing.hi);
}

// Original: MAIN.DLL 0x20938541
// Retail is hand-written assembly. EAX supplies the latitude.
static long SnapLatitude(long latitude)
{
    return NearestSeed(latitude, ImportTable.global.state->seed8_lat.i, g_latitudeSpacing.i);
}

// Original: MAIN.DLL 0x20938559
// Retail is hand-written assembly. EAX, EBX and ECX supply seed, target and spacing.
static unsigned long NearestSeed(unsigned long seed, unsigned long target, unsigned long spacing)
{
    g_seedDistance = 0x7fffffff;
    do {
        seed += spacing;
    } while (ApproachingSeed(seed, target));
    do {
        seed -= spacing;
    } while (ApproachingSeed(seed, target));
    return seed + spacing;
}

// Original: MAIN.DLL 0x20938578
// Retail is hand-written assembly. EAX and EBX supply seed and target.
static bool ApproachingSeed(unsigned long seed, unsigned long target)
{
    unsigned long difference = seed - target;
    long distance = (long)difference < 0 ? 0UL - difference : difference;
    bool closer = distance < g_seedDistance;
    g_seedDistance = distance;
    return closer;
}
