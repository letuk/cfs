#include "autopilot.h"
#include "controls/controls.h"
#include "dynamics/airdata.h"
#include "dynamics/motion.h"

extern unsigned g_rawHeading, g_rawBank;
extern double g_degreesPerRadian;

// GLOBAL: SIM1 0x2201ff34
int g_lateralError;
// GLOBAL: SIM1 0x2201ff3c
double g_headingUnitsPerDegree = 182.0444;
// GLOBAL: SIM1 0x2201ff44
double g_degreesPerHeadingUnit = 0.005493164;
// GLOBAL: SIM1 0x2201ff7c
double g_bankLimitSlope;
// GLOBAL: SIM1 0x2201ffc2
unsigned short g_trackCourse;
// GLOBAL: SIM1 0x2201ffc4
short g_headingCorrection;
// GLOBAL: SIM1 0x2201fff6
short g_commandPitch;
// GLOBAL: SIM1 0x2201fff8
short g_commandBank;
// GLOBAL: SIM1 0x22020020
short g_commandHeading;
// GLOBAL: SIM1 0x22020028
short g_lateralReference;
// GLOBAL: SIM1 0x2202002a
short g_lateralPosition;
// GLOBAL: SIM1 0x2202003c
unsigned char g_trackHeading;
// GLOBAL: SIM1 0x22020049
int g_headingError;
// GLOBAL: SIM1 0x22021a18
int g_yawInput;
// GLOBAL: SIM1 0x22021a80
double g_highSpeedBankLimit;
// GLOBAL: SIM1 0x22021a88
double g_lowSpeedBankLimit;
// GLOBAL: SIM1 0x22021a90
double g_bankHighSpeed;
// GLOBAL: SIM1 0x22021a98
double g_bankLowSpeed;
// GLOBAL: SIM1 0x220229c0
Controller g_yawDamper;
// GLOBAL: SIM1 0x22022160
Controller g_landingYaw;
// GLOBAL: SIM1 0x22023080
Controller g_landingBank;
// GLOBAL: SIM1 0x22023300
Controller g_headingController;

int LimitControl();
double BankLimit();
double LimitCommand();

// Original: SIM1.sim 0x22006906
// FUNCTION: SIM1 0x22006906
void MixRudderCommand(short rudder)
{
    // Retail saves AX before the auto-coordination multiply and restores
    // it at 0x22006939, so the input slot receives the original word.
    g_rudderInputs[1].value = rudder;
    ImportTable.global->rudder_pos = MixControlInputs(g_rudderInputs);
}

// Original: SIM1.sim 0x22010e00
// FUNCTION: SIM1 0x22010e00
__declspec(naked) void InitializeBankLimits()
{
    // The two assembly entries at 0x22010e00 and 0x22010e27
    // save the same register set even on a path with no integer work.
    __asm {
        push ebx
        push esi
        push edi
    }
    g_bankLimitSlope = (g_highSpeedBankLimit - g_lowSpeedBankLimit) /
                       (g_bankHighSpeed - g_bankLowSpeed);
    __asm {
        pop edi
        pop esi
        pop ebx
        ret
    }
}

// Original: SIM1.sim 0x220113ac
// FUNCTION: SIM1 0x220113ac
void UpdateYawDamper()
{
    GLOBAL* state;
    __asm mov state, edi

    if (g_autopilotInhibit || state->sim_on_ground ||
        (!state->landme_vars.landme_autopilot_engaged && !state->yaw_damper && !state->auto_coord)) {
        g_rudderInputs[1].weight = 8192;
        g_rudderInputs[2].mode = -1;
        g_rudderInputs[2].value = 0;
        return;
    }
    g_rudderInputs[2].mode = 1;
    g_rudderInputs[1].weight = 819;
    g_lateralError = state->overspeed_warning ? g_yawInput >> 2 : g_yawInput;
    int demand;
    __asm {
        fild g_lateralError
        mov esi, offset g_yawDamper
        call EvaluateController
        fistp g_controllerOutput
        fwait
        mov eax, g_controllerOutput
        call LimitControl
        mov demand, eax
    }
    int delta = demand - g_rudderInputs[2].value;
    if (delta > 32767)
        delta = 32767;
    else if (delta < -32768)
        delta = -32767;
    g_rudderInputs[2].value += (short)((delta * 30000) >> 16);
    MixRudderCommand(state->rudder_pos);
}

// Original: SIM1.sim 0x220114a0
// FUNCTION: SIM1 0x220114a0
void UpdateLandingRudder()
{
    GLOBAL* state;
    __asm mov state, edi

    if (g_autopilotInhibit) {
        g_rudderInputs[2].mode = 1;
        g_rudderInputs[1].weight = 819;
        g_lateralError = (short)(state->landme_vars.beam_direction - (g_rawHeading >> 16) -
                                 g_headingCorrection - 32768);
        __asm {
            fild g_lateralError
            fmul g_degreesPerHeadingUnit
            mov esi, offset g_landingYaw
            call EvaluateController
            fistp g_controllerOutput
            fwait
        }
        g_rudderInputs[2].value = ClampControlWord((short)g_controllerOutput);
        MixRudderCommand(state->rudder_pos);
    }
}

// Original: SIM1.sim 0x22011525
// FUNCTION: SIM1 0x22011525
void UpdateLandingBank()
{
    if (g_autopilotInhibit) {
        g_aileronInputs[2].mode = 1;
        g_aileronInputs[1].weight = 819;
        g_lateralError = (short)(g_lateralPosition - g_lateralReference);
        __asm {
            fild g_lateralError
            fmul g_degreesPerHeadingUnit
            mov esi, offset g_landingBank
            call EvaluateController
            fistp g_controllerOutput
            fwait
        }
        g_commandBank = (short)g_controllerOutput;
    }
}

// Original: SIM1.sim 0x2201157e
// FUNCTION: SIM1 0x2201157e
void UpdateHeadingCommand()
{
    GLOBAL* state;
    __asm mov state, edi

    // The course logic stores a word, but the control loops OR only its
    // low byte into AL at 0x22011599 and 0x22011623.
    if (!g_autopilotInhibit &&
        (state->landme_vars.landme_autopilot_engaged || (g_trackHeading | (unsigned char)g_trackCourse))) {
        g_headingError = (short)((g_rawHeading >> 16) - g_commandHeading);
        // At 0x220115ca the PID result stays on the x87 stack while
        // BankLimit pushes the second operand. A double store before
        // FISTP can change which side of a half unit the command is on.
        __asm {
            mov esi, offset g_headingController
            fild g_headingError
            fmul g_degreesPerHeadingUnit
            call EvaluateController
            mov edi, state
            call BankLimit
            call LimitCommand
            fmul g_headingUnitsPerDegree
            fistp g_controllerOutput
            fwait
        }
        g_commandBank = (short)g_controllerOutput;
    }
    g_commandHeading = (short)(state->heading_lock_dir + state->magvar);
}

// Original: SIM1.sim 0x220130ea
// FUNCTION: SIM1 0x220130ea
__declspec(naked) short LimitControlWord()
{
    // Private AX-in/AX-out ABI. The upper half of EAX survives the call.
    __asm {
        cmp ax, 16383
        jl checkLower
        mov ax, 16383
        ret
    checkLower:
        cmp ax, -16383
        jg bounded
        mov ax, -16383
    bounded:
        ret
    }
}

// Reconstruction bridge for callers still using the C++ stack ABI.
short ClampControlWord(short value)
{
    __asm {
        mov ax, value
        call LimitControlWord
        mov value, ax
    }
    return value;
}

// Original: SIM1.sim 0x22013100
// FUNCTION: SIM1 0x22013100
__declspec(naked) int LimitControl()
{
    // The full-width entry takes its command in EAX, not on the stack.
    __asm {
        cmp eax, 16383
        jl checkLower
        mov eax, 16383
        ret
    checkLower:
        cmp eax, -16383
        jg bounded
        mov eax, -16383
    bounded:
        ret
    }
}

// Original: SIM1.sim 0x2201311a
// FUNCTION: SIM1 0x2201311a
__declspec(naked) double LimitCommand()
{
    // At 0x220115d4 the bank limit and PID command are live in ST(0:1).
    // Compare in extended precision and leave just the selected value.
    __asm {
        fcom st(1)
        fstsw ax
        sahf
        ja checkNegative
        fxch st(1)
        fstp st(0)
        ret
    checkNegative:
        fchs
        fcom st(1)
        fstsw ax
        sahf
        jb keepCommand
        fxch st(1)
    keepCommand:
        fstp st(0)
        ret
    }
}

// Original: SIM1.sim 0x22013136
// FUNCTION: SIM1 0x22013136
__declspec(naked) double BankLimit()
{
    // Private EDI entry. Keep the PID command underneath the live speed
    // and leave the limit above it for LimitCommand. The original uses
    // FSTSW/SAHF for both thresholds without spilling either operand.
    __asm {
        cmp [edi]GLOBAL.landme_vars.landme_autopilot_engaged, 0
        je checkSpeed
        fld g_highSpeedBankLimit
        jmp done
    checkSpeed:
        fld g_airForward
        fmul g_feetPerSecondToKnots
        fcom g_bankHighSpeed
        fstsw ax
        sahf
        jb checkLow
        fstp st(0)
        fld g_highSpeedBankLimit
        jmp done
    checkLow:
        fcom g_bankLowSpeed
        fstsw ax
        sahf
        ja interpolate
        fstp st(0)
        fld g_lowSpeedBankLimit
        jmp done
    interpolate:
        fsub g_bankLowSpeed
        fmul g_bankLimitSlope
        fadd g_lowSpeedBankLimit
    done:
        ret
    }
}

// GLOBAL: SIM1 0x22020038
unsigned char g_holdAttitude;
// GLOBAL: SIM1 0x2202003e
unsigned char g_levelWings;
// GLOBAL: SIM1 0x22020057
short g_bankError;
// GLOBAL: SIM1 0x22020018
short g_maxCommandBank = 5460;
// GLOBAL: SIM1 0x2202001a
short g_minCommandBank = -5460;
// GLOBAL: SIM1 0x220200c9
short g_bankAdjustment;
// GLOBAL: SIM1 0x22022ea0
Controller g_bankController;
// GLOBAL: SIM1 0x22022f00
Controller g_rollRateController;

// Original: SIM1.sim 0x220068d8
// FUNCTION: SIM1 0x220068d8
void MixAileronCommand(short aileron)
{
    g_aileronInputs[1].value = aileron;
    ImportTable.global->ailer_pos = MixControlInputs(g_aileronInputs);
}

// Original: SIM1.sim 0x22011606
// FUNCTION: SIM1 0x22011606
void UpdateBankControl()
{
    GLOBAL* state;
    __asm mov state, edi

    // Private entry from UpdateGuidance. The mode test at 0x2201160f
    // uses AL throughout, including just the low byte of trackCourse.
    __asm {
        cmp [edi]GLOBAL.landme_vars.landme_autopilot_engaged, 0
        jne engaged
        xor al, al
        or al, g_holdAttitude
        or al, g_trackHeading
        or al, g_levelWings
        or al, byte ptr g_trackCourse
        jz followBank
    }

engaged:
    g_aileronInputs[2].mode = 1;
    g_aileronInputs[1].weight = 819;
    if (g_levelWings)
        g_commandBank = 0;
    {
        short error = (short)((g_rawBank >> 16) - g_commandBank);
        if (error >= 5460)
            error = 5460;
        else if (error <= -5460)
            error = -5460;
        g_bankError = error;
    }
    // LimitControl consumes EAX. Keep the bounded angle contribution
    // on the caller's stack across the rate controller, as at 0x220116a6.
    __asm {
        mov esi, offset g_bankController
        fild g_bankError
        fmul g_degreesPerHeadingUnit
        call EvaluateController
        fistp g_controllerOutput
        fwait

        mov eax, g_controllerOutput
        call LimitControl
        push eax

        fld g_bodyBankRate
        fmul g_degreesPerRadian
        mov esi, offset g_rollRateController
        call EvaluateController
        fistp g_controllerOutput
        fwait
        mov edx, g_controllerOutput
        pop eax
        add eax, edx
        call LimitControl
        mov g_aileronInputs[2 * SIZE ControlInput].value, ax

        // The stdcall slot is four bytes, but only the low word is passed.
        mov edi, state
        sub esp, 2
        push [edi]GLOBAL.ailer_pos
        call MixAileronCommand
    }
    return;

followBank:
    // The disabled path at 0x220116f1 tracks the current attitude.
    short bank = (short)(g_rawBank >> 16);
    if (bank >= g_maxCommandBank)
        bank = g_maxCommandBank;
    else if (bank <= g_minCommandBank)
        bank = g_minCommandBank;
    g_commandBank = bank;
    g_bankAdjustment = 0;
}
