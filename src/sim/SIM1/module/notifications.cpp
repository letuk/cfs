#include "module/state.h"
#include "dynamics/airdata.h"
#include "dynamics/motion.h"
#include "ground/contact.h"
#include "engine/runtime.h"

extern double g_positionToFeet, g_inverse65535, g_feetToPosition, g_scale65535;
extern double g_scale32767, g_sideslip, g_feetToMeters, g_terrainFeet;
extern int g_initialPitchUnits, g_useLocalEngines;
void ReadAttitude();
double GetRatedRpm();

// GLOBAL: SIM1 0x22021310
unsigned g_previousWheelContacts;

// Original: SIM1.sim 0x220050b0
// FUNCTION: SIM1 0x220050b0
void AlignToGround()
{
    UpdateGroundAttitude();
    __int64 altitude = (__int64)((ImportTable.global->static_cg_to_ground *
        g_positionToFeet * g_inverse65535 + g_terrainFeet) * g_feetToPosition * g_scale65535);
    ImportTable.global->plane0time.alt.f = (unsigned short)altitude;
    ImportTable.global->plane0time.alt.i = (long)(altitude >> 16);
    ImportTable.global->plane0time.pitch = g_initialPitchUnits;
    ReadAttitude();
}

// Original: SIM1.sim 0x22005130
// FUNCTION: SIM1 0x22005130
void UpdateCrashModel()
{
    if (ImportTable.global->crash_seq == 1) {
        if (((AircraftModels*)ImportTable.remaining[0].linkage)->get(&ImportTable.global->acc_plane0) != 1)
            ((AircraftModels*)ImportTable.remaining[0].linkage)->set(&ImportTable.global->acc_plane0, 1);
    } else if (ImportTable.global->crash_seq >= 7) {
        ImportTable.global->crash_seq = 6;
        if (ImportTable.global->crash_aircraft_damage && ImportTable.global->crash_model_available) {
            if (((AircraftModels*)ImportTable.remaining[0].linkage)->get(&ImportTable.global->acc_plane0) != 2)
                ((AircraftModels*)ImportTable.remaining[0].linkage)->set(&ImportTable.global->acc_plane0, 2);
        } else {
            ImportTable.global->crash_seq = 5;
        }
    }
}

// Original: SIM1.sim 0x220051b0
// FUNCTION: SIM1 0x220051b0
void ReportAirData()
{
    ((WarningNotifications*)ImportTable.remaining[7].linkage)->airData(
                    (int)(g_airSpeed * g_feetToMeters * g_scale65535),
                    (int)(g_angleOfAttack * g_scale32767), (int)(g_sideslip * g_scale32767));
}

// Original: SIM1.sim 0x22005200
// FUNCTION: SIM1 0x22005200
void ReportWheelContact()
{
    GLOBAL* state = ImportTable.global;
    if (state->crash_seq || state->pause_flag || state->sim_disabled)
        return;

    int event[4];
    if (g_wheelContacts > 0) {
        event[0] = 1;
        event[1] = state->surface_type;
        event[2] = state->ground_velocity;
        event[3] = 0;
        ((SimulatorOutput*)ImportTable.remaining[2].linkage)->set(9, (LPARAM)event);
        g_previousWheelContacts = g_wheelContacts;
    } else if (g_previousWheelContacts > 0) {
        event[0] = 0;
        ((SimulatorOutput*)ImportTable.remaining[2].linkage)->set(9, (LPARAM)event);
        g_previousWheelContacts = 0;
    }
}

// Original: SIM1.sim 0x2200d280
// FUNCTION: SIM1 0x2200d280
void ReportEngineState(const LATLONALTPBH* previous)
{
    EngineSummary summary;
    summary.powerFraction = summary.systemLoss = 0.0;
    summary.boostActive = summary.running = 0;
    if (g_useLocalEngines) {
        for (unsigned i = 0; i < ImportTable.global->number_of_engines; ++i) {
            RuntimeEngine* engine = g_engines[i];
            if (summary.powerFraction < engine->powerFraction)
                summary.powerFraction = engine->powerFraction;
            if (summary.systemLoss < engine->systemLoss)
                summary.systemLoss = engine->systemLoss;
            summary.boostActive |= engine->boostActive;
            summary.running |= engine->running;
        }
    } else {
        double rpm = 0.0;
        for (unsigned i = 0; i < ImportTable.global->number_of_engines; ++i) {
            RuntimeEngine* engine = g_engines[i];
            if (rpm < engine->rpm)
                rpm = engine->rpm;
            summary.running |= engine->running;
        }
        summary.powerFraction = rpm / GetRatedRpm();
    }
    summary.size = sizeof(summary);
    ((WarningNotifications*)ImportTable.remaining[7].linkage)->frame(0, 0, &summary, previous);
}
