#ifndef SIM1_AUTOPILOT_H
#define SIM1_AUTOPILOT_H

#include "module/state.h"

// In the assembly routines EDI holds the shared state and ESI selects
// the controller. The guidance dispatcher and its direct callees inherit
// EDI. A local state pointer exposes that input to the C++ routines.
struct Controller {
    double proportional, integral, fineIntegral, derivative;
    double integralRange, fineRange, derivativeRange;
    double sum, fineSum, previous;
};
typedef char CheckController[offsetof(Controller, sum) == 0x38 &&
    offsetof(Controller, previous) == 0x48 && sizeof(Controller) == 0x50 ? 1 : -1];

struct TrimLinkage {
    FS6LINK header;
    void* other[4];
    void (*resetYaw)(int);
    void (*trim)(int);
    void (*resetRoll)(int);
};
typedef char CheckTrimSlot[offsetof(TrimLinkage, resetYaw) == 0x28 &&
    offsetof(TrimLinkage, trim) == 0x2c && offsetof(TrimLinkage, resetRoll) == 0x30 ? 1 : -1];

extern short g_autopilotInhibit;
extern int g_autopilotHeight, g_controllerOutput;
// Private call only. Load ESI and ST(0) before calling, then consume
// ST(0) directly with FISTP or pass it to the bank limiter.
double EvaluateController();
int RoundControl(double value);
extern short g_commandPitch, g_commandBank;
extern double g_feetPerSecondToKnots;
extern double g_headingUnitsPerDegree, g_degreesPerHeadingUnit;
extern unsigned char g_holdAttitude;
short ClampControlWord(short value);
void InitializeBankLimits();
void UpdateAutopilot();
// Private entry points below inherit EDI from UpdateAutopilot.
void UpdateGuidance();
void BeginLanding();
void LimitAutopilotRate();
void UpdateBeamDistance();
void SelectAutopilotModes();
void SetLandingEngineControls();
void UpdateBeamCourse();
void UpdateLandingGlide();
void UpdateLandingFlare();
void UpdateLandingRudder();
void UpdateLandingBank();
void RestoreLandingControls();
void UpdateLandingConfiguration();
void UpdateApproachFlare();
void UpdateCourse();
void UpdateGlideSlope();
void UpdateAutoThrottle();
void UpdateAltitudeCommand();
void UpdateHeadingCommand();
void LimitLandingAttitude();
void UpdateBankControl();
void UpdatePitchControl();
void UpdateYawDamper();

#endif
