#include <math.h>
#include <fs6/navigation.h>
#include "autopilot.h"
#include "ground/contact.h"

extern double g_forwardGroundSpeed;
extern unsigned g_rawPitch;
extern short g_alphaUnits, g_headingCorrection;
extern unsigned char g_holdAltitude, g_trackHeading, g_levelWings, g_glideSlope;
extern unsigned short g_glideArmed;

// GLOBAL: SIM1 0x2201ff8a
double g_landingStopSpeed = 0.026;
// GLOBAL: SIM1 0x2201ff92
int g_beamNorth;
// GLOBAL: SIM1 0x2201ff96
int g_beamEast;
// GLOBAL: SIM1 0x2201ff9a
__int64 g_beamNorthSquared;
// GLOBAL: SIM1 0x2201ffa2
__int64 g_beamEastSquared;
// GLOBAL: SIM1 0x22020002
short g_flightPathAngle;
// GLOBAL: SIM1 0x22020008
int g_beamDistance;
// GLOBAL: SIM1 0x22020034
unsigned char g_modeStatus;
// GLOBAL: SIM1 0x22020037
unsigned char g_approachMode;
// GLOBAL: SIM1 0x22020039
unsigned char g_backCourse;
// GLOBAL: SIM1 0x2202003b
unsigned char g_previousGlideSlope;
// GLOBAL: SIM1 0x2202003d
unsigned char g_navMode;
// GLOBAL: SIM1 0x220200cd
short g_savedLandingTrim;
// GLOBAL: SIM1 0x22020103
int g_previousLandMe;
// GLOBAL: SIM1 0x22020107
int g_previousAutopilot;
// GLOBAL: SIM1 0x22020113
int g_flareArmed;
// GLOBAL: SIM1 0x22026690
int g_flareEnabled;

// Module 20 slots used here. The position conversion reads the high
// 48 bits of longitude and writes the eastward displacement.
struct NavigationServices {
    FS6LINK header;
    void* other[12];
    void (*longitudeDistance)(const ANGL48*, const LATLONALT*, SIF48*);
    void* other4c[18];
    void (*rateNotice)(int, int, int, int, int, int, int, int);
};
typedef char CheckNavigationSlots[offsetof(NavigationServices, longitudeDistance) == 0x48 &&
    offsetof(NavigationServices, rateNotice) == 0x94 ? 1 : -1];

// Original: SIM1.sim 0x2200f205
// FUNCTION: SIM1 0x2200f205
__declspec(naked) int RoundedDistance()
{
    // EDX:EAX supplies a signed 64-bit radicand. The private frame at
    // 0x2200f205 provides the memory operand required by FILD and FISTP.
    __asm {
        push ebp
        mov ebp, esp
        add esp, -8
        mov [ebp-4], edx
        mov [ebp-8], eax
        fild qword ptr [ebp-8]
        fsqrt
        fistp qword ptr [ebp-8]
        fwait
        mov eax, [ebp-8]
        leave
        ret
    }
}

// Reconstruction bridge for callers using a typed 64-bit argument.
int DistanceFromSquare(__int64 squared)
{
    int distance;
    __asm {
        mov edx, dword ptr squared[4]
        mov eax, dword ptr squared
        call RoundedDistance
        mov distance, eax
    }
    return distance;
}

// Original: SIM1.sim 0x22010fe8
// FUNCTION: SIM1 0x22010fe8
void BeginLanding()
{
    GLOBAL* state;
    __asm mov state, edi

    if (!g_previousLandMe && state->land_me) {
        g_savedLandingTrim = state->elvtrm_pos;
        state->landme_vars.landing_complete = 0;
        if ((int)g_groundContacts >= 3 && fabs(g_forwardGroundSpeed) <= g_landingStopSpeed)
            state->landme_vars.landing_complete = 1;
    }
}

// Original: SIM1.sim 0x22011039
// FUNCTION: SIM1 0x22011039
void LimitAutopilotRate()
{
    GLOBAL* state;
    __asm mov state, edi

    unsigned short limit;
    if (state->landme_vars.landme_autopilot_engaged)
        limit = 256;
    else if (state->autop_master == 1)
        limit = 1024;
    else
        return;
    if (state->sim_speed > limit) {
        ((NavigationServices*)ImportTable.remaining[8].linkage)->rateNotice(
            2, 2, 0xf480, 0xf481, 0xf482, 0xf483, 0, 0);
        state->sim_speed = limit;
    }
}

// Original: SIM1.sim 0x22011117
// FUNCTION: SIM1 0x22011117
__declspec(naked) VOR_INFO_STRUCTURE* GetPrimaryVor()
{
    // The receiver lookup returns both the pointer in EAX and its zero
    // flag. The branch at 0x22011225 consumes ZF immediately.
    __asm {
        push ebx
        push esi
        push edi
        mov edi, ImportTable.global
        mov eax, [edi]GLOBAL.vor_info_ptr
        or eax, eax
        jz done
        mov eax, [eax]VOR_ADF_INFO.vor1_offset
        or eax, eax
    done:
        pop edi
        pop esi
        pop ebx
        ret
    }
}

// Original: SIM1.sim 0x22011132
// FUNCTION: SIM1 0x22011132
void UpdateBeamDistance()
{
    GLOBAL* state;
    __asm mov state, edi

    const LATLONALT& target = state->landme_vars.beam_target;
    const LATLONALT& position = state->plane0time.lla;
    ANGL48 delta;
    delta.pad = 0;
    delta.lo = target.lon.lo - position.lon.lo;
    delta.hi = target.lon.hi - position.lon.hi - (target.lon.lo < position.lon.lo);
    SIF48 east;
    ((NavigationServices*)ImportTable.remaining[8].linkage)->longitudeDistance(&delta, &position, &east);
    g_beamEast = east.i;
    g_beamNorth = target.lat.i - position.lat.i - (target.lat.f < position.lat.f);
    int northFeet = (int)((__int64)g_beamNorth * 840 >> 8);
    int eastFeet = (int)((__int64)g_beamEast * 840 >> 8);
    g_beamNorthSquared = (__int64)northFeet * northFeet;
    g_beamEastSquared = (__int64)eastFeet * eastFeet;
    g_beamDistance = DistanceFromSquare(g_beamNorthSquared + g_beamEastSquared);
    g_flightPathAngle = (short)(-((int)g_rawPitch >> 16) - g_alphaUnits);
    VOR_INFO_STRUCTURE* vor = GetPrimaryVor();
    g_headingCorrection = vor ? vor->magvar : 0;
}

// Original: SIM1.sim 0x22011234
// FUNCTION: SIM1 0x22011234
void SelectAutopilotModes()
{
    GLOBAL* state;
    __asm mov state, edi

    g_modeStatus = g_holdAltitude = g_holdAttitude = g_approachMode = 0;
    g_backCourse = g_glideSlope = g_trackHeading = g_navMode = g_levelWings = 0;
    if (state->landme_vars.landme_autopilot_engaged || !state->autop_master)
        return;

    if (!state->pp_pitot && state->altit_lock)
        g_holdAltitude = 1;
    if (!state->pp_nav) {
        VOR_INFO_STRUCTURE* vor = GetPrimaryVor();
        if (!vor || !vor->signal_strength) {
            state->apr_hold = state->bc_hold = state->gs_hold = state->nav1_lock = 0;
        } else {
            if (vor->code & 0x80) {
                if (state->apr_hold)
                    g_approachMode = 1;
                if (!(vor->code & 0x20) && state->bc_hold)
                    g_backCourse = g_approachMode = 1;
            }
            if (vor->code & 0x40) {
                if (state->gs_hold) {
                    g_glideSlope = 1;
                    if (!g_previousGlideSlope) {
                        g_glideArmed = 1;
                        if (g_flareEnabled)
                            g_flareArmed = 1;
                    }
                }
                g_previousGlideSlope = (unsigned char)state->gs_hold;
            }
            if (!(state->vor1_back_course_flags & 1) && state->nav1_lock)
                g_navMode = 1;
        }
    }
    if (!state->pp_turn_coord && state->wing_leveler)
        g_levelWings = 1;
    if (!state->pp_heading && state->heading_lock)
        g_trackHeading = 1;
    if (!state->pp_attitude && state->att_hold)
        g_holdAttitude = 1;
}
