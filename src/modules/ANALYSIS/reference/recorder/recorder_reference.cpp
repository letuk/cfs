// Readable reference for recorder/flight_recorder.asm. The event chains ignore
// callback results. The C++ loops express the intended counts independently of
// the register contents on entry and after calls into the simulator.

#include <string.h>

extern "C" {
#include "recorder/recorder.h"
#include "module/imports.h"
#include "landing/landing_analysis.h"
#include "course/course_analysis.h"
}

namespace {

enum {
    chainSample = 5,
    chainCrash = 12,
    chainScenery = 14,
    crashEvent = 0x1002b,
    lastCrashStep = 4,
    landingTicks = 2,
    armHeight = 34,
    startHeight = 30,
    startFraction = 0x7ae5,
    landingSpeed = 0xc7f, // Raw true airspeed
    heapRetry = 1,
    pathBytes = 0x59e4
};

enum {
    pathEnd = 0,
    pathVertex = 0x0e,
    pathMove = 0x0f,
    pathLine = 0x10,
    pathOrigin = 0x2f,
    originFormat = 0x2e,
    originScale = 0x200,
    pathStyle = 0x51,
    pathColor = 0xf00f,
    pathBegin = 0x76
};

const unsigned sampleBytes = SAMPLE_CAPACITY * sizeof(FlightSample);

// Original: ANALYSIS.DLL 0x20694000
int g_crashed;
// Original: ANALYSIS.DLL 0x20694004
int g_clearRequested;
// Original: ANALYSIS.DLL 0x20694008
FlightSample g_emptySample;
// Original: ANALYSIS.DLL 0x20694024
unsigned g_sampleCount;
// Original: ANALYSIS.DLL 0x20694028
FlightSample g_currentSample;
// Original: ANALYSIS.DLL 0x20694044
FlightSample* g_samples;
// Original: ANALYSIS.DLL 0x20694048
int g_crashHandlerActive;
// Original: ANALYSIS.DLL 0x2069404c
int g_courseHandlerActive;
// Original: ANALYSIS.DLL 0x20694050
unsigned short* g_coursePath;
// Original: ANALYSIS.DLL 0x20694054
FlightSample g_unusedSample;
// Original: ANALYSIS.DLL 0x20694070
unsigned char g_ticksToSample;
// Original: ANALYSIS.DLL 0x20694071
unsigned char g_sampleInterval = 1;
// Original: ANALYSIS.DLL 0x20694072
unsigned char g_landingPhase;
// Original: ANALYSIS.DLL 0x20694073
unsigned char g_courseIntervals[] = { 5, 14, 29 };
// Original: ANALYSIS.DLL 0x20694076
unsigned g_courseDepths[] = { 50, 250, 500 };

int HandleCrash(unsigned value, unsigned data);
int RecordFlight(unsigned value, unsigned data);
int DrawCoursePath(unsigned value, unsigned data);
void AddSample();
void ThinSamples();
void BuildCoursePath();
unsigned short* AddPathPoint(unsigned slot, unsigned index, unsigned short* cursor);
void ClearSamples();
void CopySampleField(unsigned index, void* destination, unsigned offset, unsigned size);
void StoreSample(unsigned index, const FlightSample* sample);

} // namespace

// Original: ANALYSIS.DLL 0x20691020
void ModuleInit()
{
    ImportTable.api.link->memory_alloc(heapRetry, sampleBytes, (void**)&g_samples, 0);
    ClearSamples();
    ImportTable.events.link->add(chainSample, RecordFlight);
}

// Original: ANALYSIS.DLL 0x2069108e
void ModuleDeinit()
{
    EventLinkage* events = ImportTable.events.link;
    events->remove(chainSample, RecordFlight);
    if (g_crashHandlerActive) {
        events->remove(chainCrash, HandleCrash);
        g_crashHandlerActive = 0;
    }
    if (g_courseHandlerActive) {
        events->remove(chainScenery, DrawCoursePath);
        g_courseHandlerActive = 0;
    }

    if (g_coursePath)
        ImportTable.api.link->memory_free((void**)&g_coursePath);
    if (g_samples)
        ImportTable.api.link->memory_free((void**)&g_samples);

    GLOBAL* state = ImportTable.global.state;
    state->sysmode_bitmap &= ~SYSMODE_ANALYSIS;
    state->analysis_mode = ANALYSIS_OFF;
}

// Original: ANALYSIS.DLL 0x206911b2
void Unused18()
{
}

// The linkage functions check the allocated capacity, so unused slots are
// accessible. An out-of-range index leaves the destination untouched.
// Original: ANALYSIS.DLL 0x206911b9
void GetSample(unsigned index, FlightSample* sample)
{
    if (index < SAMPLE_CAPACITY)
        CopySampleField(index, sample, 0, sizeof(*sample));
}

// Original: ANALYSIS.DLL 0x206911e2
void GetSamplePosition(unsigned index, LATLONALT* position)
{
    if (index < SAMPLE_CAPACITY)
        CopySampleField(index, position, offsetof(FlightSample, position), sizeof(*position));
}

// Original: ANALYSIS.DLL 0x20691207
void GetSampleStatus(unsigned index, unsigned char* status)
{
    if (index < SAMPLE_CAPACITY)
        CopySampleField(index, status, offsetof(FlightSample, status), sizeof(*status));
}

// Original: ANALYSIS.DLL 0x2069122c
void SetSample(unsigned index, const FlightSample* sample)
{
    if (index < SAMPLE_CAPACITY)
        StoreSample(index, sample);
}

// Original: ANALYSIS.DLL 0x2069124d
unsigned GetSampleCount()
{
    return g_sampleCount;
}

// Original: ANALYSIS.DLL 0x20691259
void SetSampleCount(unsigned count)
{
    if (count < SAMPLE_CAPACITY)
        g_sampleCount = count;
}

namespace {

// The data argument is an address. Retail reads it before checking the
// event number. The handler leaves an incidental value in EAX.
// Original: ANALYSIS.DLL 0x20691277
int HandleCrash(unsigned value, unsigned data)
{
    if (ImportTable.global.state->analysis_mode == ANALYSIS_MANEUVER &&
        *(const unsigned*)data == 0 && value == crashEvent)
        g_crashed = 1;
    return 0;
}

// Original: ANALYSIS.DLL 0x206912ae
int RecordFlight(unsigned, unsigned data)
{
    GLOBAL* state = ImportTable.global.state;
    if (g_clearRequested || state->analysis_course_clear)
        ClearSamples();

    int mode = state->analysis_mode;
    if (mode == ANALYSIS_OFF)
        return data;

    // A crash with a recorded history can finish an analysis during pause.
    bool crash = state->crash_seq != 0 && state->crash_seq <= lastCrashStep;
    if (crash && !g_sampleCount)
        return data;

    if (!crash || (mode != ANALYSIS_MANEUVER && mode != ANALYSIS_LANDING)) {
        if (state->pause_flag)
            return data;

        if (mode == ANALYSIS_MANEUVER && !g_crashHandlerActive) {
            ImportTable.events.link->add(chainCrash, HandleCrash);
            g_crashHandlerActive = 1;
        }
        if (mode == ANALYSIS_COURSE) {
            if (state->analysis_course_display && !g_courseHandlerActive) {
                ImportTable.events.link->add(chainScenery, DrawCoursePath);
                g_courseHandlerActive = 1;
            }
            if (!state->analysis_course_record)
                return data;
        }
        if (mode == ANALYSIS_LANDING) {
            if (state->fs_clamp)
                return data;

            if (g_landingPhase <= 1) {
                // Ground altitude has eight fraction bits. The shift in retail
                // replaces the fractional borrow with the last bit shifted out.
                const SIF48& altitude = state->plane0time.lla.alt;
                long ground = state->ground_alt;
                unsigned height = (unsigned)altitude.i - (ground >> 8) - ((ground >> 7) & 1);
                unsigned short fraction = (unsigned short)(altitude.f - ((ground & 0xff) << 8));

                if (!g_landingPhase) {
                    if (height < armHeight)
                        return data;
                    ++g_landingPhase;
                }
                if (height > startHeight || (height == startHeight && fraction > startFraction))
                    return data;
                ++g_landingPhase;
                ClearSamples();
            }
        }

        // A reload of N gives one sample opportunity every N + 1 ticks.
        if ((signed char)--g_ticksToSample >= 0)
            return data;
        if (mode < ANALYSIS_COURSE)
            g_ticksToSample = landingTicks;
        else if (mode == ANALYSIS_COURSE)
            g_ticksToSample = g_courseIntervals[state->analysis_course_resolution];
        else
            g_ticksToSample = g_sampleInterval;

        AddSample();
        mode = state->analysis_mode;
        if (mode == ANALYSIS_COURSE)
            return data;
        if (mode < ANALYSIS_COURSE) {
            if (state->airspeed_true > landingSpeed || !state->sim_on_ground)
                return data;
        } else if (!g_crashed && (!state->crash_seq || state->crash_seq > lastCrashStep)) {
            return data;
        }
    }

    if (mode < ANALYSIS_COURSE) {
        g_landingPhase = 0;
        ShowLandingAnalysis();
        ClearSamples();
    } else {
        g_crashed = 0;
        if (g_crashHandlerActive) {
            ImportTable.events.link->remove(chainCrash, HandleCrash);
            g_crashHandlerActive = 0;
        }
        ShowCourseAnalysis();
    }

    state->analysis_mode = ANALYSIS_OFF;
    state->sysmode_bitmap &= ~SYSMODE_ANALYSIS;
    ClearSamples();
    return data;
}

// Original: ANALYSIS.DLL 0x2069153b
void AddSample()
{
    GLOBAL* state = ImportTable.global.state;
    LATLONALT* position = &state->plane0time.lla;
    if (memcmp(position, &g_currentSample.position, sizeof(*position)) == 0)
        return;

    ImportTable.api.link->memory_copy(&g_currentSample.position, position, sizeof(*position));
    g_currentSample.status = state->sim_on_ground ? SAMPLE_ON_GROUND : SAMPLE_AIRBORNE;
    StoreSample(g_sampleCount, &g_currentSample);
    if (++g_sampleCount >= SAMPLE_CAPACITY)
        ThinSamples();
}

// Slot zero stays in place. The scratch record receives the last retained
// sample. The interval rotates, so 128 becomes 1 on the next pass.
// Original: ANALYSIS.DLL 0x206915cd
void ThinSamples()
{
    unsigned destination = 1;
    for (unsigned source = 2; source < SAMPLE_CAPACITY; source += 2) {
        CopySampleField(source, &g_emptySample, 0, sizeof(g_emptySample));
        StoreSample(destination++, &g_emptySample);
    }
    g_sampleCount = destination;
    g_sampleInterval = (unsigned char)((g_sampleInterval << 1) | (g_sampleInterval >> 7));
}

// Original: ANALYSIS.DLL 0x2069160a
int DrawCoursePath(unsigned, unsigned data)
{
    GLOBAL* state = ImportTable.global.state;
    if (state->analysis_course_display && state->analysis_mode == ANALYSIS_COURSE) {
        BuildCoursePath();
        ImportTable.graphics3D.link->drawScenery(g_coursePath);
    }
    return data;
}

// Original: ANALYSIS.DLL 0x20691662
void BuildCoursePath()
{
    if (!g_coursePath) {
        FS6API* api = ImportTable.api.link;
        api->memory_alloc(heapRetry, pathBytes, (void**)&g_coursePath, 0);
        api->memory_set(g_coursePath, 0, pathBytes);
    }

    unsigned short* cursor = g_coursePath;
    *cursor++ = pathBegin;
    if (g_sampleCount >= 2) {
        *cursor++ = pathStyle;
        *cursor++ = pathColor;

        // Start at the newest sample. The initial move uses one depth slot.
        int index = g_sampleCount - 1;
        unsigned remaining = g_courseDepths[ImportTable.global.state->analysis_course_depth];
        unsigned short slot = 0;
        cursor = AddPathPoint(slot, index, cursor);
        *cursor++ = pathMove;
        *cursor++ = slot;
        while (--index >= 0 && --remaining != 0) {
            slot ^= 1;
            cursor = AddPathPoint(slot, index, cursor);
            *cursor++ = pathLine;
            *cursor++ = slot;
        }
    }
    *cursor = pathEnd;
}

// Each point sets a new origin and defines a vertex at that origin. The
// three coordinates occupy six bytes apiece in the little-endian stream.
// Original: ANALYSIS.DLL 0x20691773
unsigned short* AddPathPoint(unsigned slot, unsigned index, unsigned short* cursor)
{
    LATLONALT position;
    GetSamplePosition(index, &position);
    *cursor++ = pathOrigin;
    *cursor++ = originFormat;
    *cursor++ = 0;
    *cursor++ = 0;
    *cursor++ = 0;
    *cursor++ = originScale;
    *cursor++ = 0;

    memcpy(cursor, &position.lat.f, 6);
    cursor += 3;
    memcpy(cursor, &position.lon.lo, 6);
    cursor += 3;
    memcpy(cursor, &position.alt.f, 6);
    cursor += 3;

    *cursor++ = pathVertex;
    *cursor++ = (unsigned short)slot;
    *cursor++ = 0;
    *cursor++ = 0;
    *cursor++ = 0;
    return cursor;
}

// Clearing the history leaves the last position, landing phase, crash latch
// and sampling clock intact.
// Original: ANALYSIS.DLL 0x20691804
void ClearSamples()
{
    FS6API* api = ImportTable.api.link;
    api->memory_set(&g_emptySample, 0, sizeof(g_emptySample));
    api->memory_set(g_samples, 0, sampleBytes);
    ImportTable.global.state->analysis_course_clear = 0;
    g_clearRequested = 0;
    g_sampleCount = 0;
}

// Original: ANALYSIS.DLL 0x20691889
void CopySampleField(unsigned index, void* destination, unsigned offset, unsigned size)
{
    unsigned char* sample = (unsigned char*)&g_samples[index];
    ImportTable.api.link->memory_copy(destination, sample + offset, size);
}

// Original: ANALYSIS.DLL 0x206918d1
void StoreSample(unsigned index, const FlightSample* sample)
{
    ImportTable.api.link->memory_copy(&g_samples[index], (void*)sample, sizeof(*sample));
}

} // namespace
