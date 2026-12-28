#include "state.h"
#include "events.h"
#include "engine/runtime.h"

extern double g_leftBrake, g_rightBrake;
extern int g_engineControlOverride, g_starterOverride, g_useLocalEngines;

void UpdateFrame();
void UpdatePeriodicSystems(unsigned, unsigned);
void ApplyWheelBrake(double*);
void ToggleParkingBrake();
void ToggleFirstMagneto(RuntimeEngine*);
void ToggleSecondMagneto(RuntimeEngine*);
void EngageStarter(RuntimeEngine*);
void ToggleEngineBoost();
void ToggleAutoStart(int);
void AdjustAileronTrim(int);
void AdjustRudderTrim(int);

// Original: SIM1.sim 0x22001020
// FUNCTION: SIM1 0x22001020
void HandleFrameEvent(unsigned, unsigned)
{
    UpdateFrame();
    ((EventServices*)ImportTable.remaining[1].linkage)->post(20, 147, 0);
}

// Original: SIM1.sim 0x2200af10
// FUNCTION: SIM1 0x2200af10
int RegisterControls()
{
    EventServices* events = (EventServices*)ImportTable.remaining[1].linkage;
    return events->add(12, HandleControlEvent) ? -1 : 0;
}

// Original: SIM1.sim 0x2200af30
// FUNCTION: SIM1 0x2200af30
int UnregisterControls()
{
    EventServices* events = (EventServices*)ImportTable.remaining[1].linkage;
    return events->remove(12, HandleControlEvent) ? -1 : 0;
}

// Original: SIM1.sim 0x2200af50
// FUNCTION: SIM1 0x2200af50
void HandleControlEvent(unsigned event, unsigned)
{
    switch (event) {
    case 0x10034:
        ApplyWheelBrake(&g_leftBrake);
        ApplyWheelBrake(&g_rightBrake);
        break;
    case 0x100b8: ApplyWheelBrake(&g_leftBrake); break;
    case 0x100b9: ApplyWheelBrake(&g_rightBrake); break;
    case 0x100d8: ToggleParkingBrake(); break;
    case 0x10188: ToggleSecondMagneto(&g_engine1); break;
    case 0x10189: ToggleFirstMagneto(&g_engine1); break;
    case 0x1018c: EngageStarter(&g_engine1); break;
    case 0x1018e: ToggleSecondMagneto(&g_engine2); break;
    case 0x1018f: ToggleFirstMagneto(&g_engine2); break;
    case 0x10192: EngageStarter(&g_engine2); break;
    case 0x10194: ToggleSecondMagneto(&g_engine3); break;
    case 0x10195: ToggleFirstMagneto(&g_engine3); break;
    case 0x10198: EngageStarter(&g_engine3); break;
    case 0x1019a: ToggleSecondMagneto(&g_engine4); break;
    case 0x1019b: ToggleFirstMagneto(&g_engine4); break;
    case 0x1019e: EngageStarter(&g_engine4); break;
    case 0x1029a: ToggleEngineBoost(); break;
    case 0x102b0: ToggleAutoStart(g_engineControlOverride ? 2 : 0); break;
    case 0x102e4: AdjustAileronTrim(2); break;
    case 0x102e5: AdjustAileronTrim(1); break;
    case 0x102e6: AdjustRudderTrim(2); break;
    case 0x102e7: AdjustRudderTrim(1); break;
    }
}

// Original: SIM1.sim 0x2200f2d3
// FUNCTION: SIM1 0x2200f2d3
void StopAircraft()
{
    GLOBAL* state = ImportTable.global;
    if (state->engine_type == 1 && !g_starterOverride) {
        state->eng1.starter = 3;
        state->eng2.starter = 3;
        state->eng3.starter = 3;
        state->eng4.starter = 3;
        g_starterOverride = 0;
    }
    if (g_useLocalEngines) {
        state->eng1.lf_mag = (unsigned short)g_engine1.magneto1;
        state->eng1.rt_mag = (unsigned short)g_engine1.magneto2;
        state->eng2.lf_mag = (unsigned short)g_engine2.magneto1;
        state->eng2.rt_mag = (unsigned short)g_engine2.magneto2;
        state->eng3.lf_mag = (unsigned short)g_engine3.magneto1;
        state->eng3.rt_mag = (unsigned short)g_engine3.magneto2;
        state->eng4.lf_mag = (unsigned short)g_engine4.magneto1;
        state->eng4.rt_mag = (unsigned short)g_engine4.magneto2;
    }
    UnregisterControls();
}

// Original: SIM1.sim 0x22001040
// FUNCTION: SIM1 0x22001040
void HandleEngineEvent(unsigned event, unsigned value)
{
    UpdatePeriodicSystems(event, value);
}
