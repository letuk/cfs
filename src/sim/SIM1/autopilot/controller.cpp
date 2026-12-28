#include "autopilot.h"
#include "dynamics/motion.h"

// GLOBAL: SIM1 0x2201ffaa
short g_autopilotInhibit;
// GLOBAL: SIM1 0x2201ff30
int g_autopilotHeight;
// GLOBAL: SIM1 0x2201ff64
int g_controllerOutput;

// Reconstruction helper. The assembly at 0x22011a13
// converts ST(0) with FISTP using the active x87 rounding mode.
int RoundControl(double value)
{
    int result;
    __asm {
        fld value
        fistp result
        fwait
    }
    return result;
}

// Private x87 ABI. ESI selects the controller, ST(0) holds the error
// on entry and the command on return. The original keeps both live
// through the range checks. FST saves each integral as a double while
// the current command still uses the extended-precision accumulator.
// Original: SIM1.sim 0x22013192
// FUNCTION: SIM1 0x22013192
__declspec(naked) double EvaluateController()
{
    __asm {
        fld st(0)
        fmul [esi]Controller.proportional

        fld st(1)
        fabs
        fcomp [esi]Controller.integralRange
        fstsw ax
        sahf
        jb integrate
        fldz
        fstp [esi]Controller.sum
        jmp checkFine

    integrate:
        fld st(1)
        fmul g_stepSeconds
        fmul [esi]Controller.integral
        fadd [esi]Controller.sum
        fst [esi]Controller.sum
        faddp st(1), st

    checkFine:
        fld st(1)
        fabs
        fcomp [esi]Controller.fineRange
        fstsw ax
        sahf
        jb integrateFine
        fldz
        fstp [esi]Controller.fineSum
        jmp checkDerivative

    integrateFine:
        fld st(1)
        fmul g_stepSeconds
        fmul [esi]Controller.fineIntegral
        fadd [esi]Controller.fineSum
        fst [esi]Controller.fineSum
        faddp st(1), st

    checkDerivative:
        fld st(1)
        fabs
        fcomp [esi]Controller.derivativeRange
        fstsw ax
        sahf
        ja saveError
        fld st(1)
        fsub [esi]Controller.previous
        fmul [esi]Controller.derivative
        fdiv g_stepSeconds
        faddp st(1), st

    saveError:
        fxch st(1)
        fstp [esi]Controller.previous
        ret
    }
}
