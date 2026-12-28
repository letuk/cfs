#include <stdlib.h>
#include "autopilot.h"
#include "dynamics/conversion.h"
#include "dynamics/airdata.h"

extern int g_beamNorth, g_beamEast, g_beamDistance, g_stepTicks, g_lateralError;
extern short g_flightPathAngle, g_alphaUnits, g_headingCorrection, g_commandHeading;
extern short g_lateralReference, g_lateralPosition, g_minCommandPitch, g_maxCommandPitch;
extern unsigned g_rawPitch, g_rawHeading, g_indicatedAltitudeFixed, g_maxIndicatedSpeed;
extern unsigned char g_approachMode, g_navMode, g_backCourse, g_trackHeading, g_levelWings, g_glideSlope;
extern unsigned short g_glideArmed, g_trackCourse;
extern double g_inverse32767, g_inverse128, g_feetToMeters, g_scale65535;
int RoundedDistance();

// GLOBAL: SIM1 0x2201ff6c
int g_courseLead;
// GLOBAL: SIM1 0x2201ff74
double g_courseLeadScale = 0.05016934;
// GLOBAL: SIM1 0x2201ff84
short g_courseCorrection;
// GLOBAL: SIM1 0x2201ffac
short g_glideSin;
// GLOBAL: SIM1 0x2201ffae
short g_glideCos;
// GLOBAL: SIM1 0x2201ffb0
int g_glideHeight;
// GLOBAL: SIM1 0x2201ffb6
short g_courseLimit;
// GLOBAL: SIM1 0x2201ffba
short g_inboundCourse;
// GLOBAL: SIM1 0x2201ffbc
short g_beamBearing;
// GLOBAL: SIM1 0x2201ffbe
short g_intercepting;
// GLOBAL: SIM1 0x2201ffc0
short g_interceptHeading;
// GLOBAL: SIM1 0x2201ffc8
short g_beamHeadingOffset;
// GLOBAL: SIM1 0x2201fff0
short g_landingDeviation;
// GLOBAL: SIM1 0x2201fff2
short g_glideAdjustment;
// GLOBAL: SIM1 0x2201fff4
short g_previousGlideAdjustment;
// GLOBAL: SIM1 0x22020004
int g_glideDisplacement;
// GLOBAL: SIM1 0x2202000c
unsigned short g_slantRange;
// GLOBAL: SIM1 0x2202000e
short g_glideError;
// GLOBAL: SIM1 0x2202005f
int g_courseRates[8];
// GLOBAL: SIM1 0x2202007f
int g_previousCourseError;
// GLOBAL: SIM1 0x22020083
int g_courseRate;
// GLOBAL: SIM1 0x220200a7
short g_captureLimit;
// GLOBAL: SIM1 0x220200a9
short g_crosswindSin;
// GLOBAL: SIM1 0x220200ab
short g_crosswindCos;
// GLOBAL: SIM1 0x220200ad
short g_windCorrection;
// GLOBAL: SIM1 0x220200af
short g_courseSin;
// GLOBAL: SIM1 0x220200b1
short g_courseCos;
// GLOBAL: SIM1 0x2202010b
int g_landingSpeedGain = 2000;
// GLOBAL: SIM1 0x22021f60
Controller g_glideController;
// GLOBAL: SIM1 0x220233c0
Controller g_courseController;
// GLOBAL: SIM1 0x22023020
Controller g_beamController;

// Module 20 math callbacks use 16-bit angles in four-byte argument slots.
struct AngleServices {
    FS6LINK header;
    void* other[5];
    void (*sinCos)(short, short*, short*);
    void* other30[2];
    short (*windAngle)(short, int);
    short (*bearing)(int, int);
};
typedef char CheckAngleSlots[offsetof(AngleServices, sinCos) == 0x2c &&
    offsetof(AngleServices, windAngle) == 0x38 && offsetof(AngleServices, bearing) == 0x3c ? 1 : -1];

struct CourseServices {
    FS6LINK header;
    void* other[10];
    void (*deviation)(int, short*);
};
typedef char CheckCourseSlot[offsetof(CourseServices, deviation) == 0x40 ? 1 : -1];

// Original: SIM1.sim 0x2200f1cb
// FUNCTION: SIM1 0x2200f1cb
short BeamBearing(short north, short east)
{
    return (short)(16384 - ((AngleServices*)ImportTable.remaining[8].linkage)->bearing(north, east));
}

// Original: SIM1.sim 0x2200f1fd
// FUNCTION: SIM1 0x2200f1fd
__declspec(naked) int RoundedDistance32()
{
    // The narrow entry zero-extends EAX into the shared EDX:EAX ABI.
    __asm {
        xor edx, edx
        call RoundedDistance
        ret
    }
}

// Reconstruction helper for the common glide geometry at 0x22012331 and 0x220124ec.
static inline int GlideDeviation(GLOBAL* state)
{
    g_flightPathAngle = (short)(-(int)(g_rawPitch >> 16) - g_alphaUnits);
    ((AngleServices*)ImportTable.remaining[8].linkage)->sinCos(
        (short)-state->landme_vars.beam_incline, &g_glideSin, &g_glideCos);
    int tangent = (int)((__int64)g_glideSin * 4294967296i64 / g_glideCos) >> 17;
    unsigned elevation = state->landme_vars.beam_target.alt.i;
    g_glideHeight = tangent * g_beamDistance * 2 + (elevation << 8) * 840;
    int difference = g_glideHeight - g_indicatedAltitudeFixed;
    g_glideDisplacement = (int)((__int64)difference * g_glideCos >> 15);
    unsigned height = g_autopilotHeight - (elevation << 16);
    unsigned vertical = (unsigned)((unsigned __int64)height * 840 >> 32);
    unsigned horizontal = (unsigned short)g_beamDistance;
    unsigned squared = vertical * vertical + horizontal * horizontal;
    __asm {
        mov eax, squared
        call RoundedDistance32
        mov g_slantRange, ax
    }
    if (g_slantRange < 10)
        g_slantRange = 10;
    return g_glideDisplacement / g_beamDistance;
}

// Reconstruction helper for the common pitch command in the two glide paths.
static inline void CaptureGlide(GLOBAL* state, int deviation)
{
    state->altit_lock = 0;
    g_glideArmed = 0;
    g_glideError = (short)-max(-910, min(deviation, 910));
    __asm {
        mov esi, offset g_glideController
        fild g_glideError
        fmul g_degreesPerHeadingUnit
        call EvaluateController
        fmul g_headingUnitsPerDegree
        fistp g_controllerOutput
        fwait
    }
    g_commandPitch = (short)max(g_minCommandPitch, min(g_controllerOutput, g_maxCommandPitch));
}

// Original: SIM1.sim 0x22012324
// FUNCTION: SIM1 0x22012324
void UpdateGlideSlope()
{
    GLOBAL* state;
    __asm mov state, edi

    if (g_glideSlope == 1) {
        int deviation = GlideDeviation(state);
        if (!g_glideArmed || (deviation <= 25 && deviation >= -25))
            CaptureGlide(state, deviation);
    } else {
        g_glideDisplacement = -g_autopilotHeight * 840;
    }
}

// Original: SIM1.sim 0x220124e3
// FUNCTION: SIM1 0x220124e3
void UpdateLandingGlide()
{
    GLOBAL* state;
    __asm mov state, edi

    g_landingDeviation = 0;
    int deviation = GlideDeviation(state);
    if (deviation >= 910 || deviation <= -910)
        g_glideAdjustment = g_previousGlideAdjustment = 0;
    CaptureGlide(state, deviation);
    int excess = state->airspeed_indicated + 2560 - g_maxIndicatedSpeed;
    if (excess >= -2560 && state->eng1.throttle_lvr_pos == 0)
        g_commandPitch -= (short)((__int64)excess * g_landingSpeedGain >> 16);
}

// Original: SIM1.sim 0x22012c58
// FUNCTION: SIM1 0x22012c58
void UpdateCaptureLimit(GLOBAL* state, short deviation)
{
    int rate = (deviation - g_previousCourseError) * 32768 / g_stepTicks;
    g_previousCourseError = deviation;
    int total = 0;
    for (int i = 0; i < 8; ++i) {
        total += rate;
        int previous = g_courseRates[i];
        g_courseRates[i] = rate;
        rate = previous;
    }
    g_courseRate = total >> 3;
    short angle = (short)(g_inboundCourse - (g_rawHeading >> 16));
    ((AngleServices*)ImportTable.remaining[8].linkage)->sinCos(angle, &g_courseSin, &g_courseCos);
    g_courseLead = RoundControl(g_courseRate * (g_courseSin * g_inverse32767) *
                                ((long)state->airspeed_indicated * g_inverse128) * g_courseLeadScale);
    g_captureLimit = (short)abs((int)((__int64)g_courseLead * 120000 >> 16));
}

// Reconstruction helper for the mode changes on course capture.
static inline void EngageCourse(GLOBAL* state)
{
    state->heading_lock = state->wing_leveler = state->att_hold = 0;
    g_levelWings = g_holdAttitude = 0;
    g_trackCourse = 1;
}

// Original: SIM1.sim 0x22012abd
// FUNCTION: SIM1 0x22012abd
void UpdateCourse()
{
    GLOBAL* state;
    __asm mov state, edi

    if (!g_approachMode && !g_backCourse && !g_navMode) {
        g_autopilotInhibit = 0;
        g_trackCourse = 0;
        return;
    }
    g_courseLimit = g_navMode ? 364 : 455;
    g_inboundCourse = (short)(state->landme_vars.beam_direction + 32768);
    if (g_backCourse)
        g_inboundCourse = (short)(g_inboundCourse + 32768);
    else if (!g_approachMode)
        g_inboundCourse -= g_headingCorrection;

    short deviation;
    ((CourseServices*)ImportTable.remaining[5].linkage)->deviation(1, &deviation);
    deviation = -deviation;
    if (!g_trackCourse) {
        UpdateCaptureLimit(state, deviation);
        if ((short)abs(deviation) > g_captureLimit)
            return;
    }
    if (deviation > g_courseLimit || deviation <= -g_courseLimit) {
        deviation = deviation > 0 ? g_courseLimit : -g_courseLimit;
        g_courseController.sum = g_courseController.fineSum = 0.0;
        if (!g_trackCourse)
            return;
    }
    g_lateralReference = deviation;
    __asm {
        mov esi, offset g_courseController
        fild g_lateralReference
        fmul g_degreesPerHeadingUnit
        call EvaluateController
        fmul g_headingUnitsPerDegree
        fistp g_controllerOutput
        fwait
    }
    int correction = g_backCourse ? -g_controllerOutput : g_controllerOutput;
    g_courseCorrection += (short)correction;
    g_commandHeading = (short)(correction + g_inboundCourse);
    g_navMode = g_trackHeading = 1;
    EngageCourse(state);
}

// Original: SIM1.sim 0x22012d21
// FUNCTION: SIM1 0x22012d21
void UpdateBeamCourse()
{
    GLOBAL* state;
    __asm mov state, edi

    AngleServices* angles = (AngleServices*)ImportTable.remaining[8].linkage;
    short wind = (short)(state->ambient_wind_dir - state->landme_vars.beam_direction + 32768);
    angles->sinCos(wind, &g_crosswindSin, &g_crosswindCos);
    int speed = (unsigned short)state->ambient_wind_vel * 33757;
    g_conversion.value = RoundControl(g_airForward * g_feetToMeters * g_scale65535);
    short ratio = (short)((__int64)speed * g_crosswindSin / g_conversion.value);
    g_windCorrection = angles->windAngle(ratio, 0);
    g_courseLimit = 910;

    int scale = max(abs(g_beamNorth >> 16), abs(g_beamEast >> 16)) + 1;
    g_beamBearing = BeamBearing((short)((g_beamNorth / scale) >> 1), (short)((g_beamEast / scale) >> 1));
    g_lateralReference = (short)(g_beamBearing - state->landme_vars.beam_direction - 32768);
    if (g_autopilotInhibit)
        return;

    g_lateralPosition = g_lateralReference;
    if (!g_intercepting)
        g_interceptHeading = (short)(g_beamBearing + (g_lateralReference < 0 ? -5460 : 5460));
    short deviation = g_lateralReference;
    if (deviation >= g_courseLimit || deviation <= -g_courseLimit) {
        deviation = deviation < 0 ? -g_courseLimit : g_courseLimit;
        g_intercepting = 1;
    } else {
        EngageCourse(state);
        g_trackHeading = 0;
        g_intercepting = 0;
    }

    if (!g_trackCourse && g_intercepting == 1) {
        g_commandHeading = g_interceptHeading + g_windCorrection;
        g_beamController.sum = g_beamController.fineSum = 0.0;
    } else {
        g_lateralError = deviation;
        __asm {
            mov esi, offset g_beamController
            fild g_lateralError
            fmul g_degreesPerHeadingUnit
            call EvaluateController
            fmul g_headingUnitsPerDegree
            fistp g_controllerOutput
            fwait
        }
        g_commandHeading = (short)(g_controllerOutput + state->landme_vars.beam_direction +
                                   g_beamHeadingOffset + 32768 + g_windCorrection);
        g_trackCourse = 1;
    }
    g_commandHeading += g_headingCorrection;
}
