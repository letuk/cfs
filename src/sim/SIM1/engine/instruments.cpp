#include "aircraft/parameters.h"
#include "piston.h"
#include "dynamics/airdata.h"
#include "dynamics/motion.h"
#include "dynamics/payload.h"
#include "dynamics/tables.h"

extern double g_inverse65535, g_inverse16384, g_scale16383;
extern double g_densityRatio, g_ambientRankine, g_minGovernedRpm;
extern unsigned g_ratedHorsepower;

// GLOBAL: SIM1 0x220261d0
int g_autoStartMixture;
// GLOBAL: SIM1 0x22021a74
int g_engineControlOverride;
// GLOBAL: SIM1 0x2201d928
double g_psfToInHg = 0.01413855;
// GLOBAL: SIM1 0x22027710
double g_powerReference;
// GLOBAL: SIM1 0x22024c20
ExhaustParameters g_exhaustParameters;
// GLOBAL: SIM1 0x2202388c
int g_coolingType;
// GLOBAL: SIM1 0x220241a0
TemperatureParameters g_headParameters;
// GLOBAL: SIM1 0x22026600
TemperatureParameters g_oilParameters;
// GLOBAL: SIM1 0x2201d5c8
double g_oilHeatFactor = 1.0;
// GLOBAL: SIM1 0x22027680
PressureParameters g_oilPressureParameters;
// GLOBAL: SIM1 0x22025920
PressureParameters g_fuelPressureParameters;
// GLOBAL: SIM1 0x22025900
TemperatureParameters g_coolantParameters;

// Original: SIM1.sim 0x2200c850
// FUNCTION: SIM1 0x2200c850
void ReadEngineControls(const ENG* shared, RuntimeEngine* engine)
{
    engine->rpm = shared->n2_rpm * g_rpmScale * g_inverse65535;
    engine->throttle = shared->throttle_lvr_pos * g_inverse16384;
    engine->propeller = shared->propeller_lvr_pos * g_inverse16384;
    engine->mixture = shared->mixture_lvr_pos * g_inverse16384;
    engine->coolingFlap = 0.0;
    engine->antiIce = shared->anti_ice;
}

// Original: SIM1.sim 0x2200c8e0
// FUNCTION: SIM1 0x2200c8e0
void SetStartingMixture(RuntimeEngine* engine)
{
    if (g_autoStartMixture && engine->starterSeconds != 0.0)
        engine->mixture = 1.0;
}

// Original: SIM1.sim 0x2200c910
// FUNCTION: SIM1 0x2200c910
void UpdateExhaustTemperature(RuntimeEngine* engine)
{
    double target;
    if (engine->running) {
        double power = engine->shaftPower * (1.0 / 550.0);
        target = max(power, 0.0) * g_exhaustParameters.scale / g_powerReference * g_exhaustParameters.gain;
    } else {
        target = g_ambientRankine;
    }
    target = max(target, g_ambientRankine);
    if (engine->boostSeconds > 315.0)
        target *= 1.5;
    double change = (target - engine->exhaustTemperature) * g_stepSeconds;
    engine->exhaustTemperature += change * g_exhaustParameters.response;
}

// Original: SIM1.sim 0x2200c9b0
// FUNCTION: SIM1 0x2200c9b0
void UpdateHeadTemperature(RuntimeEngine* engine)
{
    AircraftCurve<2> byRpm = {2, {{500, 0.6}, {2500, 1.0}}};
    double cooling = 0.0;
    if (g_coolingType == 0) {
        cooling = g_densityRatio * g_airForward / g_temperatureRatio - engine->coolingFlap * -0.2;
    } else if (g_coolingType == 1) {
        const LoadConfiguration* config = g_aircraft.data->loads;
        cooling = 250.0;
        if (g_aircraft.surfaces && config && engine->systemLoss > 0.0) {
            const SurfaceState& system = g_aircraft.surfaces[config->coolingSystem];
            if (system.flags & 8) {
                engine->coolantLevel = 0.0;
                cooling = 0.0;
            } else if (system.flags & 4) {
                engine->coolantLevel -= (0.002775 - system.lossPercent * -0.00002775) * g_stepSeconds;
                engine->coolantLevel = max(engine->coolantLevel, 0.0);
                cooling = engine->coolantLevel * 250.0;
            } else {
                cooling = (1.0 - system.lossPercent * 0.01) * (1.0 - engine->systemLoss) * 250.0;
            }
        } else {
            engine->coolantLevel = 1.0;
        }
    }

    double pressure = 1.0;
    if (engine->oilPressure < 1440.0 && engine->running)
        pressure = engine->oilPressure * (1.0 / 1440.0);
    double target;
    if (engine->running)
        target = (2.0 - pressure) * (LookupCurve((const Curve*)&byRpm, engine->rpm) * g_headParameters.reference);
    else
        target = g_ambientRankine;
    target = (target - cooling * g_headParameters.cooling) * g_headParameters.gain;
    double change = (target - engine->headTemperature) * g_stepSeconds;
    engine->headTemperature += change * g_headParameters.response;
    engine->headTemperature = max(engine->headTemperature, g_ambientRankine);
}

// Original: SIM1.sim 0x2200cc30
// FUNCTION: SIM1 0x2200cc30
void UpdateOilTemperature(RuntimeEngine* engine)
{
    AircraftCurve<2> byRpm = {2, {{500, 0.8}, {2500, 1.0}}};
    AircraftCurve<3> byPressure = {3, {{0, 25}, {720, 2}, {1440, 1}}};
    double airflow = g_densityRatio * g_airForward;
    double cooling = airflow * g_oilParameters.cooling / g_temperatureRatio;
    double target;
    if (engine->running)
        target = LookupCurve((const Curve*)&byRpm, engine->rpm) * g_oilParameters.reference;
    else
        target = g_ambientRankine;
    target = (target - cooling) * g_oilParameters.gain;
    if (engine->running && engine->oilTemperature > 760.0) {
        g_oilHeatFactor = LookupCurve((const Curve*)&byPressure, engine->oilPressure);
        target *= g_oilHeatFactor;
    }
    double change = (target - engine->oilTemperature) * g_stepSeconds;
    engine->oilTemperature += change * g_oilParameters.response;
    engine->oilTemperature = max(engine->oilTemperature, g_ambientRankine);
}

// Original: SIM1.sim 0x2200cdb0
// FUNCTION: SIM1 0x2200cdb0
void UpdateOilPressure(RuntimeEngine* engine)
{
    AircraftCurve<4> byRpm = {4, {{0, 0}, {500, 0.3}, {1400, 1}, {2000, 1}}};
    const LoadConfiguration* config = g_aircraft.data->loads;
    double target = LookupCurve((const Curve*)&byRpm, engine->rpm) * g_oilPressureParameters.reference * g_oilPressureParameters.gain;
    if (engine->rpm > g_minGovernedRpm &&
        (ImportTable.global->prop_adv_sel == 2 || ImportTable.global->prop_adv_sel == 1))
        target -= (1.0 - engine->propeller) * 864.0;

    double lossRate = 0.0;
    if (g_aircraft.surfaces && config && engine->systemLoss > 0.0) {
        const SurfaceState& system = g_aircraft.surfaces[config->oilSystem];
        if (system.flags & 8)
            engine->oilLoss = 1.0;
        if (system.flags & 4)
            lossRate = 0.00375 - engine->systemLoss * -0.00375;
        lossRate -= system.lossPercent * -0.000075;
    }
    if (ImportTable.global->emergency & 2)
        lossRate = 0.0075;
    engine->oilLoss += lossRate * g_stepSeconds;
    engine->oilLoss = min(engine->oilLoss, 1.0);
    engine->oilPressure += ((1.0 - engine->oilLoss) * target - engine->oilPressure) *
                           g_stepSeconds * g_oilPressureParameters.response;
}

// Original: SIM1.sim 0x2200cf90
// FUNCTION: SIM1 0x2200cf90
void UpdateFuelPressure(RuntimeEngine* engine)
{
    AircraftCurve<4> byRpm = {4, {{0, 0}, {500, 0.3}, {1400, 1}, {2000, 1}}};
    double target;
    if (!engine->feed.available && ImportTable.global->real_eng_stop)
        target = 0.0;
    else
        target = LookupCurve((const Curve*)&byRpm, engine->rpm) * g_fuelPressureParameters.reference * g_fuelPressureParameters.gain;
    double change = (target - engine->fuelPressure) * g_stepSeconds;
    engine->fuelPressure += change * g_fuelPressureParameters.response;
}

// Original: SIM1.sim 0x2200d090
// FUNCTION: SIM1 0x2200d090
void UpdateCoolantTemperature(RuntimeEngine* engine)
{
    AircraftCurve<4> byRpm = {3, {{0, 0}, {500, 0.91}, {2000, 1}}};
    if (g_coolingType == 1) {
        double target;
        if (engine->running) {
            target = LookupCurve((const Curve*)&byRpm, engine->rpm) * g_coolantParameters.reference;
            if (engine->coolantLevel < 0.5)
                target *= 2.0 - 2.0 * engine->coolantLevel;
        } else {
            target = g_ambientRankine;
        }
        double cooling = g_densityRatio * g_airForward * g_coolantParameters.cooling / g_temperatureRatio;
        target = (target - cooling) * g_coolantParameters.gain;
        double change = (target - engine->coolantTemperature) * g_stepSeconds;
        engine->coolantTemperature += change * g_coolantParameters.response;
        engine->coolantTemperature = max(engine->coolantTemperature, g_ambientRankine);
    }
}

// Original: SIM1.sim 0x2200d1d0
// FUNCTION: SIM1 0x2200d1d0
void UpdatePowerFraction(RuntimeEngine* engine)
{
    if (engine->running) {
        double fraction = engine->shaftPower * (1.0 / 550.0) / g_ratedHorsepower;
        fraction = min(max(fraction, 0.01), 1.0);
        engine->powerFraction -= (fraction - engine->powerFraction) * g_stepSeconds * -0.5;
    } else {
        engine->powerFraction = 0.0;
    }
}

// Original: SIM1.sim 0x2200d3c0
// FUNCTION: SIM1 0x2200d3c0
void PublishEngineInstruments(ENG* shared, const RuntimeEngine* engine)
{
    shared->manifold_pressure = (unsigned short)(engine->manifoldPressure * g_psfToInHg * 1000.0);
    shared->egt_degC = (unsigned short)(engine->exhaustTemperature * 2.9825242718446603);
    shared->cyl_head_temp_degF = (unsigned short)(engine->headTemperature - 460.15);
    shared->oil_tmp = (unsigned short)((engine->oilTemperature * (5.0 / 9.0) - 273.0) * 117.02857142857142);
    double oilPsi = engine->oilPressure * (1.0 / 144.0);
    shared->oil_prs = (unsigned short)(oilPsi * 297.8909090909091);
    shared->torque = (unsigned short)max(engine->torque, 0.0);
    if (g_engineControlOverride) {
        shared->throttle_lvr_pos = (short)(engine->throttle * g_scale16383);
        shared->propeller_lvr_pos = (unsigned short)(engine->propeller * g_scale16383);
        shared->mixture_lvr_pos = (unsigned short)(engine->mixture * g_scale16383);
    }
    if (g_autoStartMixture && engine->starterSeconds != 0.0)
        shared->mixture_lvr_pos = (unsigned short)(engine->mixture * g_scale16383);
    shared->anti_ice = (unsigned short)min(engine->antiIce, 1.0);
}
