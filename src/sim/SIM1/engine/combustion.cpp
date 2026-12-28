#include <math.h>
#include "piston.h"
#include "dynamics/airdata.h"
#include "dynamics/motion.h"
#include "dynamics/tables.h"
#include "module/services.h"

extern int g_autoStartMixture, g_coolingType;
extern double g_airDensity, g_densityRatio, g_ambientRankine, g_ambientPressure;
extern double g_loadFactor, g_propellerInertia, g_oilHeatFactor;

// GLOBAL: SIM1 0x2201d590
double g_heatRatio = 1.4;
// GLOBAL: SIM1 0x2201d598
double g_fuelHeat = 14347826.087;
// GLOBAL: SIM1 0x2201d5a0
double g_specificHeat = 133.7;
// GLOBAL: SIM1 0x2201d5a8
double g_singleMagnetoFactor = 0.97;
// GLOBAL: SIM1 0x2201d5b0
double g_carbHeatPenalty = 0.04;
// GLOBAL: SIM1 0x2201d5b8
double g_minRunningRpm = 400.0;
// GLOBAL: SIM1 0x2201d5c0
double g_starterRpm = 900.0;
// GLOBAL: SIM1 0x2201d628
double g_fuelSupplyFactor = 1.0;
// GLOBAL: SIM1 0x2201d840
double g_inverseTurn = 0.159154943;
// GLOBAL: SIM1 0x22023798
double g_cylinderDisplacement;
// GLOBAL: SIM1 0x220266e8
double g_compressionRatio;
// GLOBAL: SIM1 0x22025a64
unsigned g_cylinderCount;
// GLOBAL: SIM1 0x22025ee0
int g_forceIgnition;
// GLOBAL: SIM1 0x22025e6c
int g_loadSensitiveFuel;
// GLOBAL: SIM1 0x22024af0
double g_maxManifoldPressure;
// GLOBAL: SIM1 0x220261c8
double g_minManifoldPressure;
// GLOBAL: SIM1 0x220276f8
double g_boostRatio;
// GLOBAL: SIM1 0x220262f0
int g_boostType;
// GLOBAL: SIM1 0x22026478
double g_extraPressure;
// GLOBAL: SIM1 0x22026258
double g_extraBoost;
// GLOBAL: SIM1 0x22025b78
int g_supercharged;
// GLOBAL: SIM1 0x220275e0
double g_starterGain;
// GLOBAL: SIM1 0x22024e00
AircraftCurve<2> g_throttlePressure;
// GLOBAL: SIM1 0x22024bc0
AircraftCurve<5> g_engineFriction;
// GLOBAL: SIM1 0x22024b60
AircraftCurve<5> g_torqueEfficiency;
// GLOBAL: SIM1 0x22026300
AircraftCurve<5> g_combustionEfficiency;
// GLOBAL: SIM1 0x22027788
double g_heatInput;
// GLOBAL: SIM1 0x22027790
double g_compressionWork;
// GLOBAL: SIM1 0x22027798
double g_engineCondition;
// GLOBAL: SIM1 0x220277a0
double g_compressionPressureRatio;
// GLOBAL: SIM1 0x220277a8
double g_ignitionFactor;
// GLOBAL: SIM1 0x220277b0
double g_overboostFactor;
// GLOBAL: SIM1 0x220277b8
double g_engineRps;
// GLOBAL: SIM1 0x220277c0
double g_coolingFactor;
// GLOBAL: SIM1 0x220277c8
double g_intakePressure;
// GLOBAL: SIM1 0x220277d0
double g_compressedPressure;
// GLOBAL: SIM1 0x220277d8
double g_combustionPressure;
// GLOBAL: SIM1 0x220277e0
double g_expandedPressure;
// GLOBAL: SIM1 0x220277e8
double g_cycleWork;
// GLOBAL: SIM1 0x220277f0
double g_intakeTemperature;
// GLOBAL: SIM1 0x220277f8
double g_compressedTemperature;
// GLOBAL: SIM1 0x22027800
double g_combustionTemperature;
// GLOBAL: SIM1 0x22027808
double g_intakeVolume;
// GLOBAL: SIM1 0x22027810
double g_compressedVolume;
// GLOBAL: SIM1 0x22027818
double g_combustionVolume;
// GLOBAL: SIM1 0x22027820
double g_expandedVolume;
// GLOBAL: SIM1 0x22027828
double g_frictionTorque;
// GLOBAL: SIM1 0x22027830
double g_totalDisplacement;
// GLOBAL: SIM1 0x22027838
double g_compressionTemperatureRatio;
// GLOBAL: SIM1 0x22027840
double g_engineOmega;
// GLOBAL: SIM1 0x22027848
double g_expansionWork;
// GLOBAL: SIM1 0x22027850
double g_expansionPressureRatio;
// GLOBAL: SIM1 0x22027858
double g_manifoldRatio;
// GLOBAL: SIM1 0x22027860
double g_carbHeatFactor;

// GLOBAL: SIM1 0x2201d5d0
AircraftCurve<5> g_mixtureCurve = {5, {{0, 0}, {0.2, 0}, {0.6, 0.059}, {0.8, 0.067}, {1, 0.083}}};

// Original: SIM1.sim 0x2200d520
// FUNCTION: SIM1 0x2200d520
void InitializeCylinderCycle()
{
    g_intakeVolume = g_compressionRatio / (g_compressionRatio - 1.0) * g_cylinderDisplacement;
    g_totalDisplacement = g_cylinderCount * g_cylinderDisplacement;
    g_compressedVolume = g_intakeVolume / g_compressionRatio;
    g_combustionVolume = g_compressedVolume;
    g_expandedVolume = g_intakeVolume;
    g_compressionTemperatureRatio = pow(g_compressionRatio, g_heatRatio - 1.0);
    g_compressionPressureRatio = pow(g_compressionRatio, g_heatRatio);
    g_expansionPressureRatio = pow(1.0 / g_compressionRatio, g_heatRatio);
}

// Original: SIM1.sim 0x2200b300
// FUNCTION: SIM1 0x2200b300
void ToggleEngineBoost()
{
    if (g_boostType) {
        int active = 0;
        for (unsigned j = 0; j < ImportTable.global->number_of_engines; ++j) {
            if (!g_engines[j]->boostActive)
                active = g_engines[j]->boostActive = 1;
            else
                active = g_engines[j]->boostActive = 0;
        }
        if (active) {
            switch (g_boostType) {
            case 1: ((EngineMessages*)ImportTable.remaining[1].linkage)->notify(20, 0x8d, 0); break;
            case 2: ((EngineMessages*)ImportTable.remaining[1].linkage)->notify(20, 0x8f, 0); break;
            default: ((EngineMessages*)ImportTable.remaining[1].linkage)->notify(20, 0x8b, 0); break;
            }
        } else {
            switch (g_boostType) {
            case 1: ((EngineMessages*)ImportTable.remaining[1].linkage)->notify(20, 0x8e, 0); break;
            case 2: ((EngineMessages*)ImportTable.remaining[1].linkage)->notify(20, 0x90, 0); break;
            default: ((EngineMessages*)ImportTable.remaining[1].linkage)->notify(20, 0x8c, 0); break;
            }
        }
    } else {
        for (unsigned i = 0; i < ImportTable.global->number_of_engines; ++i)
            g_engines[i]->boostActive = 0;
        ((EngineMessages*)ImportTable.remaining[1].linkage)->notify(20, 0x91, 0);
    }
}

// Original: SIM1.sim 0x2200c640
// FUNCTION: SIM1 0x2200c640
double UpdateBoost(RuntimeEngine* engine)
{
    double target = (g_maxManifoldPressure - g_minManifoldPressure) * engine->throttle +
                    g_minManifoldPressure;
    double ratio = g_boostRatio;
    if (engine->boostActive) {
        if ((g_boostType == 1 || g_boostType == 2) && engine->boostSeconds < 312.0) {
            target += g_extraPressure;
            ratio += g_extraBoost;
            engine->boostSeconds += engine->rpm * g_stepSeconds / g_ratedRpm;
        } else if (g_boostType == 3 && engine->throttle > 0.99) {
            if (engine->boostSeconds < 315.0) {
                target += g_extraPressure;
                ratio += g_extraBoost;
                engine->boostSeconds += g_stepSeconds;
            }
        } else {
            ToggleEngineBoost();
        }
    }
    engine->boostControl -= (target - engine->manifoldPressure) * g_stepSeconds * -0.00018;
    engine->boostControl = max(min(engine->boostControl, 1.0), 0.0);
    if (!engine->boostDisabled && engine->running)
        return max(ratio * engine->boostControl, 1.0);
    return 1.0;
}

// Original: SIM1.sim 0x2200c7d0
// FUNCTION: SIM1 0x2200c7d0
double UpdateManifoldPressure(RuntimeEngine* engine)
{
    g_manifoldRatio = LookupCurve((const Curve*)&g_throttlePressure, engine->throttle);
    if (g_supercharged)
        g_manifoldRatio *= UpdateBoost(engine);
    engine->manifoldPressure = g_ambientPressure;
    if (engine->rpm > g_minRunningRpm) {
        engine->manifoldPressure *= g_manifoldRatio;
        engine->manifoldPressure -= (engine->rpm / g_ratedRpm - engine->throttle) * 176.0;
    }
    return engine->manifoldPressure;
}

// Original: SIM1.sim 0x2200bfd0
// FUNCTION: SIM1 0x2200bfd0
void ComputePistonPower(RuntimeEngine* engine)
{
    if (ImportTable.global->real_mixture && !g_autoStartMixture)
        engine->fuelAirRatio = LookupCurve((const Curve*)&g_mixtureCurve, engine->mixture) / g_densityRatio;
    else
        engine->fuelAirRatio = engine->mixture > 0.0 ? 0.083 : 0.0;

    g_engineRps = engine->rpm * (1.0 / 60.0);
    g_engineOmega = g_engineRps * 6.28318530718;
    if (g_forceIgnition)
        engine->magneto1 = engine->magneto2 = 1;
    if (engine->magneto1 && engine->magneto2)
        g_ignitionFactor = 1.0;
    else if (!engine->magneto1 && !engine->magneto2)
        g_ignitionFactor = 0.0;
    else
        g_ignitionFactor = g_singleMagnetoFactor;

    if (ImportTable.global->aircraft_carb_heat_available)
        g_carbHeatFactor = 1.0 - engine->antiIce * g_carbHeatPenalty;
    else {
        g_carbHeatFactor = 1.0;
        engine->antiIce = 0.0;
    }
    g_engineCondition = engine->systemLoss > 0.0 ? 1.0 - engine->systemLoss : 1.0;
    if (g_coolingType == 1) {
        AircraftCurve<3> coolant = {3, {{0, 0.2}, {0.1, 0.5}, {0.5, 1.0}}};
        g_coolingFactor = LookupCurve((const Curve*)&coolant, engine->coolantLevel);
    } else {
        g_coolingFactor = 1.0;
    }
    g_overboostFactor = engine->boostSeconds > 315.0 ? 0.7 : 1.0;

    g_intakeTemperature = g_ambientRankine;
    g_intakePressure = UpdateManifoldPressure(engine);
    g_compressedTemperature = g_compressionTemperatureRatio * g_intakeTemperature;
    g_compressedPressure = g_compressionPressureRatio * g_intakePressure;
    if (engine->rpm >= g_minRunningRpm && (engine->feed.available || !ImportTable.global->real_eng_stop)) {
        g_heatInput = g_fuelHeat * engine->fuelAirRatio / (engine->fuelAirRatio + 1.0);
        g_heatInput *= LookupCurve((const Curve*)&g_combustionEfficiency, engine->fuelAirRatio);
        g_heatInput *= g_ignitionFactor * g_carbHeatFactor;
        g_heatInput *= g_engineCondition * g_coolingFactor * g_overboostFactor;
    } else {
        g_heatInput = 0.0;
    }
    if (ImportTable.global->realism_sense == 100 && g_loadSensitiveFuel == 1) {
        AircraftCurve<4> supply = {4, {{-3, 0}, {-1, 0.3}, {0.1, 1}, {1, 1}}};
        g_fuelSupplyFactor += (LookupCurve((const Curve*)&supply, g_loadFactor) -
                               g_fuelSupplyFactor) * g_stepSeconds;
        g_fuelSupplyFactor = max(min(g_fuelSupplyFactor, 1.0), 0.0);
        g_heatInput *= g_fuelSupplyFactor;
    }

    WarningNotifications* audio = (WarningNotifications*)ImportTable.remaining[7].linkage;
    if (g_heatInput > 0.0) {
        engine->running = 1;
    } else {
        if (engine->running)
            audio->set(31, 0);
        engine->running = 0;
    }

    g_combustionTemperature = g_heatInput / g_specificHeat + g_compressedTemperature;
    g_combustionPressure = g_combustionTemperature * g_compressedPressure / g_compressedTemperature;
    g_expandedPressure = g_expansionPressureRatio * g_combustionPressure;
    g_expansionWork = (g_expandedPressure * g_expandedVolume - g_combustionPressure * g_combustionVolume) /
                      (1.0 - g_heatRatio);
    g_compressionWork = (g_intakePressure * g_intakeVolume - g_compressedPressure * g_compressedVolume) /
                        (1.0 - g_heatRatio);
    g_cycleWork = (g_expansionWork - g_compressionWork) * g_half;

    g_frictionTorque = LookupCurve((const Curve*)&g_engineFriction, engine->rpm);
    g_frictionTorque *= g_oilHeatFactor;
    engine->torque = g_cylinderCount * g_cycleWork * g_inverseTurn;
    engine->torque *= LookupCurve((const Curve*)&g_torqueEfficiency, engine->rpm);
    engine->torque -= g_cylinderCount * g_frictionTorque;
    engine->shaftPower = g_engineOmega * engine->torque;

    if (engine->starterSeconds > 0.0 && engine->rpm < g_starterRpm) {
        if (engine->auxiliaryTorque == 0.0)
            audio->set(30, 1);
        engine->auxiliaryTorque += (g_starterRpm - engine->rpm) * g_stepSeconds *
                                   g_propellerInertia * g_starterGain;
    } else {
        if (engine->auxiliaryTorque > 0.0)
            audio->set(30, 0);
        engine->auxiliaryTorque = 0.0;
    }
}
