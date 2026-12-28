#include "module/state.h"
#include "dynamics/airdata.h"
#include "dynamics/aerodynamics.h"
#include "dynamics/motion.h"
#include "controls/controls.h"
#include "controls/actuators.h"
#include "engine/piston.h"
#include "fuel/supply.h"
#include "ground/contact.h"

extern int g_engineCopyDisabled, g_stepTicks;
extern unsigned g_stepCount;
extern double g_inverse32767;

void SaveFlightState();
void AlignToGround();
void ReadAttitude();
void PrepareTimeSteps();
void UpdateAirframeIce();
void UpdateMassProperties();
void UpdateControlDeflections();
void UpdateType4Thrust();
void ComputeRotorAerodynamics();
void UpdateLoadFactor();
void ComputeAppliedForce();
void UpdateTurnBall();
void UpdateVacuumPump();
void UpdateAttitudeIndicator();
void UpdateHeadingFailure();
void UpdateMagneticCompass();
void UpdateCrashModel();
void ReportAirData();
void ReportEngineState(const LATLONALTPBH* previous);
void ReportWheelContact();

// GLOBAL: SIM1 0x22026024
int g_alignPending;
// GLOBAL: SIM1 0x22021a70
int g_starterOverride;
// GLOBAL: SIM1 0x2202794c
int g_motionResetPending;

// Original: SIM1.sim 0x22004cb0
// FUNCTION: SIM1 0x22004cb0
void UpdateFrame()
{
    ImportTable.global->gear_smoke = 0;
    if (ImportTable.global->slew_active) {
        g_engineCopyDisabled = 1;
        g_alignPending = 0;
        g_starterOverride = 0;
    }
    if (ImportTable.global->fs_clamp) {
        SaveFlightState();
        if (ImportTable.global->sim_on_ground)
            AlignToGround();
    } else if (g_alignPending) {
        g_alignPending = 0;
        if (ImportTable.global->sim_on_ground)
            AlignToGround();
    }

    LATLONALTPBH previous = ImportTable.global->plane0time.llapbh;
    if (!ImportTable.global->sim_disabled && !ImportTable.global->pause_flag &&
        !ImportTable.global->fs_clamp && !ImportTable.global->crash_seq) {
        PrepareTimeSteps();
        // Retail skips the entire integration block on a carried frame
        // (0x22004d73), then checks the loop bound again at 0x22004d7b.
        if (g_stepCount > 0) {
            for (unsigned step = 0; step < g_stepCount; ++step) {
                UpdateAirData();
                UpdateAirframeIce();
                UpdateMassProperties();
                UpdateAirAngles();
                UpdateControls();
                switch (ImportTable.global->engine_type) {
                case 0:
                    UpdatePistonEngines();
                    UpdatePropellers();
                    break;
                case 4:
                    UpdateType4Thrust();
                    break;
                }
                if (ImportTable.global->ac_category == 0 || ImportTable.global->ac_category == 2)
                    ComputeAerodynamics();
                if (ImportTable.global->ac_category == 1 || ImportTable.global->ac_category == 3)
                    ComputeRotorAerodynamics();

                UpdateLoadFactor();
                UpdateGroundContacts();
                ComputeAppliedForce();
                CheckFlightLimits();
                SumForcesAndMoments();
                ComputeAccelerations();
                IntegrateBodyVelocities();
                StopGroundDrift();
                IntegrateAttitude();
                IntegratePosition();
                UpdateWorldRates();
                g_motionResetPending = 0;

                UpdateTurnBall();
                UpdateVacuumPump();
                UpdateAttitudeIndicator();
                UpdateHeadingFailure();
                UpdateMagneticCompass();
                UpdateFuel(0);
                UpdateActuatorSources();
                g_engineCopyDisabled = 0;
            }
        }
    } else {
        g_stepTicks = ImportTable.global->frame_fract;
        g_stepSeconds = (unsigned)g_stepTicks * g_inverse32767;
        UpdateAirData();
        UpdateControlDeflections();
        UpdateLandingGear();
        UpdateFlaps();
        UpdateAttitudeIndicator();
        UpdateMagneticCompass();
        if (ImportTable.global->ac_category == 1 && ImportTable.global->demo_play_run)
            ComputeRotorAerodynamics();
        ReadAttitude();
    }

    UpdateCrashModel();
    ReportAirData();
    switch (ImportTable.global->engine_type) {
    case 0:
        ReportEngineState(&previous);
        break;
    case 1:
    case 3:
        ((WarningNotifications*)ImportTable.remaining[7].linkage)->frame(0, 0, 0, &previous);
        break;
    }
    ReportWheelContact();
}
