#include <stdlib.h>
#include "autopilot.h"
#include "dynamics/motion.h"
#include "dynamics/conversion.h"

extern unsigned g_rawPitch, g_rawBank;
extern double g_degreesPerRadian, g_terrainFeet, g_feetToPosition, g_scale256;

// GLOBAL: SIM1 0x2201ff5c
double g_secondsPerMinute = 60.0;
// GLOBAL: SIM1 0x2201ffd2
int g_pitchError;
// GLOBAL: SIM1 0x2201ffd6
unsigned g_indicatedAltitudeFixed;
// GLOBAL: SIM1 0x2201ffda
int g_selectedAltitudeFeet;
// GLOBAL: SIM1 0x2201ffe6
int g_verticalTarget;
// GLOBAL: SIM1 0x22020030
int g_altitudeError;
// GLOBAL: SIM1 0x22020036
unsigned char g_holdAltitude;
// GLOBAL: SIM1 0x2202003a
unsigned char g_glideSlope;
// GLOBAL: SIM1 0x2202003f
unsigned short g_glideArmed;
// GLOBAL: SIM1 0x22020041
int g_verticalSpeedError;
// GLOBAL: SIM1 0x220200c7
short g_pitchAdjustment;
// GLOBAL: SIM1 0x22020147
int g_altitudeCapture;
// GLOBAL: SIM1 0x2202014b
unsigned long g_previousSelectedAltitude;
// GLOBAL: SIM1 0x2202014f
long g_previousVerticalSpeed;
// GLOBAL: SIM1 0x22020153
int g_captureWindow = 300;
// GLOBAL: SIM1 0x22020157
int g_captureSpeed;
// GLOBAL: SIM1 0x2202015b
int g_pressureToHeight = 34046;
// GLOBAL: SIM1 0x22022098
unsigned g_bankTrimFactor;
// GLOBAL: SIM1 0x220226b4
short g_minCommandPitch;
// GLOBAL: SIM1 0x22022808
short g_maxCommandPitch;
// GLOBAL: SIM1 0x22026520
int g_defaultVerticalSpeed;
// GLOBAL: SIM1 0x22022c80
Controller g_pitchController;
// GLOBAL: SIM1 0x22023540
Controller g_pitchRateController;
// GLOBAL: SIM1 0x22023360
Controller g_verticalController;

short LimitControlWord();

// Original: SIM1.sim 0x22011729
// FUNCTION: SIM1 0x22011729
void UpdatePitchControl()
{
    GLOBAL* state;
    __asm mov state, edi

    // The glide path gate tests only the low byte of glideArmed.
    if (state->landme_vars.landme_autopilot_engaged || g_autopilotInhibit ||
        (g_holdAltitude | g_holdAttitude) || (state->gs_hold && (g_glideSlope ^ (unsigned char)g_glideArmed))) {
        short pitch = (short)(g_rawPitch >> 16);
        short error = (short)(pitch - g_commandPitch);
        if (error >= 1024)
            error = 1024;
        else if (error <= -1024)
            error = -1024;
        g_pitchError = error;
        __asm {
            mov esi, offset g_pitchController
            fild g_pitchError
            fmul g_degreesPerHeadingUnit
            call EvaluateController
            fistp g_controllerOutput
            fwait
        }
        // The first limit uses the signed trim plus a 16.16 bank
        // correction. VC5 lowers a 64-bit shift to a runtime call.
        // The original uses MUL/SHRD and hands AX to the limiter.
        unsigned bank = abs((int)g_rawBank >> 16);
        __asm {
            mov edi, state
            mov eax, g_controllerOutput
            add ax, [edi]GLOBAL.elvtrm_pos
            cwde
            mov ebx, eax
            mov eax, bank
            mov edx, g_bankTrimFactor
            mul edx
            shrd eax, edx, 16
            add eax, ebx
            call LimitControlWord
            mov [edi]GLOBAL.elvtrm_pos, ax
            fld g_bodyPitchRate
            fmul g_degreesPerRadian
            mov esi, offset g_pitchRateController
            call EvaluateController
            fistp g_controllerOutput
            fwait
            mov eax, g_controllerOutput
            add ax, [edi]GLOBAL.elvtrm_pos
            call LimitControlWord
            mov [edi]GLOBAL.elvtrm_pos, ax
            mov [edi]GLOBAL.elvtrm_ind, ax
        }
        // The private caller may enter with an unaligned stack. At
        // 0x22011827 the four possible alignment deltas are laid down
        // together so the aligned word supplies the restore distance.
        __asm {
            mov dword ptr [esp-7], 04050607h
            and esp, -4
            sub esp, 4
            and dword ptr [esp], 7
        }
        ((TrimLinkage*)ImportTable.remaining[2].linkage)->trim(0);
        __asm add esp, [esp]
    } else {
        short pitch = (short)(g_rawPitch >> 16);
        if (pitch >= g_maxCommandPitch)
            pitch = g_maxCommandPitch;
        else if (pitch <= g_minCommandPitch)
            pitch = g_minCommandPitch;
        g_commandPitch = pitch;
        g_pitchAdjustment = 0;
    }
}

// Original: SIM1.sim 0x22011885
// FUNCTION: SIM1 0x22011885
void UpdateAltitudeCommand()
{
    GLOBAL* state;
    __asm mov state, edi

    const SIF48& altitude = state->plane0time.alt;
    if (state->aircraft_vs_hold_available && state->altit_lock_var != g_previousSelectedAltitude) {
        g_altitudeCapture = 0;
        if (!state->vertical_hold_var) {
            int target = (long)state->altit_lock_var >> 16;
            // JNS tests the sign of the wrapped difference at 0x220118c4.
            long difference = (long)((unsigned)target - (unsigned)altitude.i);
            state->vertical_hold_var = difference < 0 ? -g_defaultVerticalSpeed : g_defaultVerticalSpeed;
        }
    }
    g_previousSelectedAltitude = state->altit_lock_var;
    g_previousVerticalSpeed = state->vertical_hold_var;

    // The two MULs use different parts of the unsigned 16.16 product.
    // VC5 emits library calls for the 64-bit shifts. Retail takes the
    // high word pair for selected feet and SHRD for indicated altitude.
    enum { feetPerMeter = 0x347f0 };
    __asm {
        mov edi, state
        mov eax, [edi]GLOBAL.altit_lock_var
        mov edx, feetPerMeter
        mul edx
        mov g_selectedAltitudeFeet, edx
    }
    unsigned height = ((unsigned)altitude.i << 16) | altitude.f;
    height += (state->altimeter_barom_pressure - state->global_temp_pres.barom_pressure) * g_pressureToHeight;
    __asm {
        mov eax, height
        mov edx, feetPerMeter
        mul edx
        shrd eax, edx, 16
        mov g_indicatedAltitudeFixed, eax
    }

    if (g_holdAltitude) {
        // Capture uses a signed 16.16 gain before converting to feet per
        // minute. Retain the high product bits for large altitude changes.
        int capture;
        __asm {
            mov eax, g_selectedAltitudeFeet
            mov edx, g_indicatedAltitudeFixed
            shr edx, 16
            sub eax, edx
            mov g_altitudeError, eax
            mov edx, 04ccch
            imul edx
            shrd eax, edx, 16
            mov edx, 60
            imul edx
            mov capture, eax
        }
        int speed;
        if (g_altitudeCapture) {
            speed = (unsigned)g_defaultVerticalSpeed >> 16;
            if (capture < 0)
                speed = -speed;
        } else {
            speed = state->vertical_hold_var >> 16;
        }

        if (g_altitudeError >= 0) {
            if (g_altitudeError <= g_captureWindow)
                speed = min(speed, g_altitudeError + g_captureWindow);
        } else if (-g_altitudeError <= g_captureWindow) {
            speed = max(speed, g_altitudeError - g_captureWindow);
        }
        if (abs(speed) >= abs(capture)) {
            speed = capture;
            g_altitudeCapture = 1;
            state->vertical_hold_var = 0;
        }

        g_captureSpeed = speed;
        g_verticalTarget = speed;
        // The vertical loop rounds the extended speed difference directly.
        __asm {
            fld g_worldY
            fmul g_secondsPerMinute
            fild g_verticalTarget
            fsubp st(1), st
            fistp g_verticalSpeedError
            mov esi, offset g_verticalController
            fild g_verticalSpeedError
            call EvaluateController
            fmul g_headingUnitsPerDegree
            fistp g_controllerOutput
            fwait
        }
        short pitch = (short)(g_commandPitch + g_controllerOutput);
        if (pitch >= g_maxCommandPitch)
            pitch = g_maxCommandPitch;
        else if (pitch <= g_minCommandPitch)
            pitch = g_minCommandPitch;
        if ((g_indicatedAltitudeFixed >> 16) >= 20000 && pitch <= -1820)
            pitch = -1820;
        g_commandPitch = pitch;
    } else {
        // The inactive path at 0x22011a9b clears both integrators
        // through ESI and leaves the previous error intact.
        __asm {
            mov esi, offset g_verticalController
            fldz
            fst [esi]Controller.sum
            fstp [esi]Controller.fineSum
        }
        g_verticalTarget = 0;
    }
}

// Original: SIM1.sim 0x22013059
// FUNCTION: SIM1 0x22013059
void LimitLandingAttitude()
{
    GLOBAL* state;
    __asm mov state, edi

    if (!state->landme_vars.landme_autopilot_engaged)
        return;
    if ((unsigned(abs((int)ImportTable.state->attitude[0])) >> 16) > 0x2aab ||
        (unsigned(abs((int)ImportTable.state->attitude[1])) >> 16) > 0x2aab) {
        state->landme_vars.airspeed_set = 90;
        g_commandPitch = 0;
        g_commandBank = 0;
    } else if ((short)state->landme_vars.beam_incline >= 0) {
        g_conversion.value = RoundControl(g_terrainFeet * g_feetToPosition * g_scale256);
        int height = ImportTable.state->position[2].whole - (unsigned(g_conversion.value) >> 8);
        if (height <= 30)
            g_commandBank = 0;
    }
}
