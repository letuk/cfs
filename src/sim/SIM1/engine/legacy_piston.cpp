#include <math.h>
#include "runtime.h"
#include "fixed.h"
#include "dynamics/conversion.h"
#include "dynamics/tables.h"
#include "aircraft/parameters.h"

extern int g_useLocalEngines, g_engineControlOverride, g_propellerEnabled;
extern unsigned short g_legacyRpm, g_limitedDensity;
extern short g_shortStepTicks;
extern unsigned g_ratedHorsepower, g_legacyPropellerDiameter;
extern double g_airForward, g_feetToMeters, g_scale65535, g_inchesToFeet;
extern double g_ambientFahrenheit, g_legacyPropellerInertia, g_radiansToRpm;
extern double g_half, g_airDensity;
void PublishLegacyEngines();
void StartLegacyEngines();

extern unsigned short g_legacyOilPressureGain;
extern unsigned short g_legacyOilHeatGain;
extern unsigned short g_legacyOilPressureOffset;
extern unsigned short g_legacyOilHeatOffset;
extern unsigned short g_legacyBladeScale;
extern unsigned short g_legacyFixedBlade;
extern unsigned short g_legacyHighBlade;
extern unsigned short g_legacyLowBlade;
extern unsigned short g_legacySingleMagPower;
extern unsigned short g_legacyMixtureScale;
extern unsigned short g_legacyMixtureLimit;
extern unsigned g_legacyEgtScale;
extern unsigned short g_legacyIdlePower;
extern unsigned short g_legacyPowerRange;
extern unsigned short g_legacyCarbHeatPower;
extern unsigned short g_legacyPressureRpmScale;
extern unsigned short g_legacyPowerHeatScale;
extern short g_legacyMixtureCurve[17];
extern short g_legacyTorqueGrid[81];
extern short g_legacyThrustGrid[81];

#pragma pack(push, 1)
struct LegacyPiston {
    unsigned short reserved, starterTicks;
    int intake;
    short pressureLoss;
    unsigned short excessHeat, mixture, pressureTicks;
};
#pragma pack(pop)
typedef char CheckLegacyPiston[sizeof(LegacyPiston) == 16 ? 1 : -1];

// GLOBAL: SIM1 0x2201d78b
LegacyPiston g_legacyPistons[4] = {
    { 0, 0, 0x7fffffff }, { 0, 0, 0x7fffffff },
    { 0, 0, 0x7fffffff }, { 0, 0, 0x7fffffff }
};
// GLOBAL: SIM1 0x2201d760
unsigned short g_legacyVersion = 0x600;
// GLOBAL: SIM1 0x2201d762
unsigned short g_minimumTorque = 1;
// GLOBAL: SIM1 0x2201d764
unsigned short g_mixtureCommand;
// GLOBAL: SIM1 0x2201d766
unsigned short g_densityPower;
// GLOBAL: SIM1 0x2201d768
unsigned short g_manifoldLimit;
// GLOBAL: SIM1 0x2201d76a
unsigned short g_legacyTorqueFactor;
// GLOBAL: SIM1 0x2201d76c
unsigned short g_legacyThrustFactor;
// GLOBAL: SIM1 0x2201d76e
unsigned short g_legacyOilHeat;
// GLOBAL: SIM1 0x2201d770
unsigned short g_legacyOilPressure;
// GLOBAL: SIM1 0x2201d772
unsigned short g_legacyPower;
// GLOBAL: SIM1 0x2201d774
unsigned short g_legacyDensity;
// GLOBAL: SIM1 0x2201d776
unsigned char g_windmilling;
// GLOBAL: SIM1 0x2201d787
unsigned short g_bladeCoordinate;
// GLOBAL: SIM1 0x2201d789
unsigned short g_advanceCoordinate;
// GLOBAL: SIM1 0x220219b0
unsigned short g_legacyAdvance;
// GLOBAL: SIM1 0x2201d7cb
double g_legacyInterval = 1.0 / 6.0;
// GLOBAL: SIM1 0x2201d7d3
double g_powerHeat = 103.3;
// GLOBAL: SIM1 0x2201d7db
double g_oilHeatTransfer = 0.0267;
// GLOBAL: SIM1 0x2201d7e3
double g_legacyHeadResponse = 0.006;

// Original: SIM1.sim 0x2200ed77
// FUNCTION: SIM1 0x2200ed77
short LookupPropellerGrid(const short* grid)
{
    unsigned row = g_bladeCoordinate >> 13;
    unsigned column = g_advanceCoordinate >> 13;
    const short* cell = &grid[row * 9 + column];
    short fraction = (g_advanceCoordinate & 8191) << 2;
    short low = InterpolateFixed(cell[0], short(cell[1] - cell[0]), fraction);
    short high = InterpolateFixed(cell[9], short(cell[10] - cell[9]), fraction);
    return InterpolateFixed(low, short(high - low), (g_bladeCoordinate & 8191) << 2);
}

// Original: SIM1.sim 0x2200ee0a
// FUNCTION: SIM1 0x2200ee0a
void UpdateInducedVelocity(ENG* engine)
{
    double halfSpeed = g_airForward * g_half;
    double diameter = (int)g_legacyPropellerDiameter * g_inchesToFeet;
    engine->induced_velocity = halfSpeed + sqrt(halfSpeed * halfSpeed +
        max(0L, engine->thrust_lbs) /
        (3.14159265358979323846 * (diameter * diameter) * g_airDensity * g_half)) - g_airForward;
}

// Reconstruction helpers for the retail FISTP conversions at 0x2200e84d,
// 0x2200e8d5, 0x2200ea2f, 0x2200eb2d and 0x2200ece3. A VC5 cast truncates.
static short RoundEngineWord(double value)
{
    short result;
    __asm {
        fld value
        fistp result
    }
    return result;
}

static int RoundEngineSpeed(double value)
{
    int result;
    __asm {
        fld value
        fistp result
    }
    return result;
}

// Reconstruction helper for the starter and magneto transitions.
static void UpdateLegacyIgnition(GLOBAL* state, ENG* engine, LegacyPiston* piston)
{
    int fueled = engine->fuel_vars.fuel_available || !state->real_eng_stop;
    if (((state->emergency & 1) && engine->oil_tmp > 16000) ||
        ((state->emergency & 2) && (short)engine->oil_prs <= 1500)) {
        engine->combustion = 0;
    } else {
        if (!engine->combustion) {
            int ignition = state->real_magnetos ?
                state->sim_airframe_type == '3' || engine->starter == 4 || g_legacyRpm != 0 :
                engine->starter != 0;
            if (ignition && fueled && engine->ff_pph_ssl)
                engine->combustion = 1;
        }
        if (engine->combustion) {
            engine->lf_mag = engine->starter >= 2 && engine->starter <= 4;
            engine->rt_mag = engine->starter != 0 && engine->starter != 2;
            if (!engine->starter || !fueled || !engine->ff_pph_ssl)
                engine->combustion = 0;
        }
    }
    if (engine->starter == 4 && ++piston->starterTicks >= 7) {
        engine->starter = 3;
        piston->starterTicks = 0;
    }
}

// Reconstruction helper for the carburetor ice accumulator.
static void ApplyCarburetorHeat(GLOBAL* state, ENG* engine, LegacyPiston* piston)
{
    if (g_legacyVersion >= 0x510) {
        if (!state->aircraft_carb_heat_available)
            return;
        if (!state->slew_active) {
            unsigned ticks = (unsigned short)g_shortStepTicks;
            if ((state->inside_a_cloud & 1) && (state->in_cloud_charact & 1) &&
                state->ambient_temp_degC <= 1280 && !engine->anti_ice) {
                unsigned loss = (unsigned short)(7 * state->realism_sense) * ticks;
                piston->intake = max(0, (int)(piston->intake - loss));
            } else {
                unsigned recovery = (2100 + (engine->anti_ice ? 60000 : 0)) * ticks;
                piston->intake = (int)min(0x7fffffffU, piston->intake + recovery);
            }
        }
        g_legacyPower = Product(piston->intake >> 15 & 0xfffe, g_legacyPower, 16);
    }
    if (engine->anti_ice)
        g_legacyPower = Product(g_legacyPower, g_legacyCarbHeatPower, 16);
}

// Reconstruction helper for the legacy manifold, mixture and exhaust model.
static void UpdateLegacyPower(GLOBAL* state, ENG* engine, LegacyPiston* piston)
{
    g_manifoldLimit = Product(state->ambient_pres_mbar, 0xf1ec, 15);
    int target = g_manifoldLimit;
    if (engine->combustion) {
        int deficit = max(0, (int)(short)(16384 - engine->n2_rpm));
        unsigned short rpm = (g_rpmRange >> 2) + g_baseRpm;
        unsigned short correction = (unsigned short)((rpm * deficit * 20u) >> 16);
        unsigned ratio = ((unsigned)g_legacyPower << 16) / g_ratedHorsepower;
        target = Product(ratio, g_manifoldLimit, 16) + correction;
        target = max(3072, min(target, (int)g_manifoldLimit));
    } else if (g_legacyRpm >= 200) {
        int drop = Product(16384 - engine->throttle_lvr_pos, (short)g_manifoldLimit, 14);
        target = Product(0xe666, (short)g_manifoldLimit - drop, 16);
    }
    engine->manifold_pressure += (short)(target - engine->manifold_pressure) * 10240 >> 16;

    piston->mixture = (unsigned short)(((unsigned)g_mixtureCommand << 16) / g_legacyDensity);
    unsigned short mixture = min((short)piston->mixture, (short)g_legacyMixtureLimit);
    unsigned short factor = LookupFixed16(g_legacyMixtureCurve, mixture * g_legacyMixtureScale);
    g_legacyPower = Product(factor, g_legacyPower, 16);
    g_densityPower = engine->combustion ? max(1u, Product(g_legacyPower, g_limitedDensity, 16)) : 0;

    unsigned heat = (g_legacyPower * 235 / g_ratedHorsepower) << 16;
    if (!engine->combustion)
        heat = 0;
    int lever = state->real_mixture ? engine->mixture_lvr_pos : 0x3400;
    heat = Product((heat / max(50, lever)) >> 1, g_limitedDensity, 16);
    heat = min(16384u, (heat * g_legacyEgtScale) >> 8);
    engine->egt_degC += ((int)heat - (short)engine->egt_degC) * 5120 >> 16;
}

// Reconstruction helper for propeller acceleration in the six Hz update.
static void UpdateLegacyRpm(ENG* engine)
{
    int torque = g_densityPower * 5252 / max(100, (int)g_legacyRpm);
    engine->torque = min(32767, torque);
    torque = engine->torque;
    if (!torque && g_legacyRpm) {
        g_windmilling = 1;
        g_conversion.low = RoundEngineWord(g_airForward * g_feetToMeters);
        torque = (short)(g_conversion.low * 2);
    }
    torque = SaturateWord(torque - (short)engine->absorbed_torque);
    if (!engine->combustion)
        torque = SaturateWord(torque - 75);
    if (engine->starter == 4 && (short)(200 - g_legacyRpm) >= 0)
        torque += 200 - g_legacyRpm + (engine->combustion ? 0 : 75);
    g_conversion.low = (short)torque;
    short rpm = RoundEngineWord(g_conversion.low / g_legacyPropellerInertia *
        g_legacyInterval * g_radiansToRpm + (short)g_legacyRpm);
    g_legacyRpm = max(0, (int)rpm);
}

// Reconstruction helper for the two oil gauges. A small positive
// difference still advances the instrument by one unit.
static void MoveGauge(unsigned short& gauge, int target, int response)
{
    short error = short(target - gauge);
    if (error) {
        int change = error * response >> 16;
        gauge += change ? change : 1;
    }
}

// Reconstruction helper for the oil and cylinder head temperature model.
static void UpdateLegacyOil(GLOBAL* state, ENG* engine, LegacyPiston* piston)
{
    unsigned short pressure = (unsigned short)Product(g_legacyRpm, g_legacyPressureRpmScale, 12);
    if (engine->combustion)
        pressure = SaturateWord((short)pressure + (short)g_legacyOilPressureOffset);
    g_legacyOilPressure = min(16383u, pressure * (unsigned)g_legacyOilPressureGain);
    if (state->emergency & 2) {
        piston->pressureLoss = SaturateWord(piston->pressureLoss - 512);
    } else {
        piston->pressureLoss = 0;
        if (g_legacyOilPressure >= 15500) {
            piston->pressureTicks += 64;
            if (piston->pressureTicks >= 16384)
                piston->pressureTicks = 0;
        } else {
            piston->pressureTicks = max(0, (int)piston->pressureTicks - 8);
        }
    }
    MoveGauge(engine->oil_prs, max(0, SaturateWord(g_legacyOilPressure + piston->pressureLoss)), 5120);

    int heat = 0;
    if (engine->combustion) {
        unsigned ratio = ((unsigned)g_legacyPower << 16) / (unsigned short)g_ratedHorsepower;
        int offset = SaturateWord((short)Product(ratio, g_legacyPowerHeatScale, 16) +
                                  (short)g_legacyOilHeatOffset);
        heat = (unsigned short)Product((unsigned short)offset, g_legacyOilHeatGain, 12);
        if (heat >= 32768)
            heat = 32767;
    }
    g_conversion.low = RoundEngineWord(g_airForward * g_feetToMeters);
    heat = max(0, (int)(short)(heat - g_conversion.low * 16));
    heat += (short)(state->ambient_temp_degC - 3840) >> 1;
    g_legacyOilHeat = min(16383, max(0, (int)(short)heat));
    piston->excessHeat = state->emergency & 1 ? min(16383, piston->excessHeat + 100) : 0;
    MoveGauge(engine->oil_tmp, min(16383, g_legacyOilHeat + piston->excessHeat), 64);

    double target = (double)(short)g_densityPower / (int)g_ratedHorsepower * g_powerHeat +
                    (short)engine->oil_tmp * g_oilHeatTransfer + g_ambientFahrenheit;
    engine->cyl_head_temp_degF += (target - engine->cyl_head_temp_degF) * g_legacyHeadResponse;
}

// Reconstruction helper for governor pitch, absorbed torque and thrust.
static void UpdateLegacyPropeller(GLOBAL* state, ENG* engine)
{
    g_conversion.value = RoundEngineSpeed(g_airForward * g_feetToMeters * g_scale65535);
    unsigned advance = max(0, g_conversion.value) / max(100, (int)g_legacyRpm);
    unsigned diameter = g_legacyPropellerDiameter;
    g_legacyAdvance = (unsigned short)(advance * 744 / diameter);
    g_advanceCoordinate = g_legacyAdvance * 2;
    if (state->prop_adv_sel == 1) {
        short lever = short(engine->propeller_lvr_pos + 1024);
        engine->propeller_lvr_pos = max(0, min(16383, (int)lever));
    }
    if (state->prop_adv_sel) {
        unsigned target = Product(engine->propeller_lvr_pos, g_rpmRange, 16) + g_baseRpm;
        short change = short((g_legacyRpm - target) * 2);
        short blade = short(engine->blade_angle_pdeg + max(-250, min(250, (int)change)));
        engine->blade_angle_pdeg = max((short)g_legacyLowBlade, min((short)g_legacyHighBlade, blade));
    } else {
        engine->blade_angle_pdeg = g_legacyFixedBlade;
    }
    g_bladeCoordinate = (engine->blade_angle_pdeg - g_legacyLowBlade) * g_legacyBladeScale;
    g_legacyTorqueFactor = LookupPropellerGrid(g_legacyTorqueGrid);
    g_legacyThrustFactor = LookupPropellerGrid(g_legacyThrustGrid);

    unsigned squared = (unsigned)g_legacyRpm * g_legacyRpm / 3600;
    unsigned __int64 fifthPower = (unsigned __int64)diameter * diameter * diameter * diameter * diameter;
    unsigned torque = Product((unsigned)(fifthPower / 0x3cc00), squared, 8);
    torque = Product(torque, g_legacyTorqueFactor, 8);
    torque = (unsigned)(((unsigned __int64)torque * g_limitedDensity >> 16) / 421);
    engine->absorbed_torque = max((unsigned)g_minimumTorque, min(32767u, torque));

    g_conversion.value = RoundEngineSpeed(g_airForward * g_feetToMeters * g_scale65535);
    short speed = (short)((__int64)31 * g_conversion.value >> 20);
    int power = g_legacyRpm / max(10, (int)speed) * engine->absorbed_torque;
    int thrust = (int)((__int64)power * g_legacyThrustFactor >> 20);
    if (!g_propellerEnabled) {
        engine->thrust_lbs = g_windmilling ? -thrust : thrust;
        unsigned short rpm = (unsigned short)(((unsigned)g_legacyRpm << 16) / g_rpmScale);
        if (rpm != engine->n2_rpm)
            engine->n1_rpm = engine->n2_rpm = rpm;
    }
    g_windmilling = 0;
    UpdateInducedVelocity(engine);
}

// Original: SIM1.sim 0x2200e2a3
// FUNCTION: SIM1 0x2200e2a3
void UpdateLegacyPiston(ENG* engine, LegacyPiston* piston)
{
    GLOBAL* state = ImportTable.global;
    if (!state->aircraft_carb_heat_available)
        engine->anti_ice = 0;
    engine->rpm_scaler = g_rpmScale = ((g_rpmRange >> 2) + g_baseRpm) * 4;
    unsigned rpm = min(60000u, (unsigned)engine->n2_rpm) * g_rpmScale;
    g_legacyRpm = (rpm + 32768) >> 16;
    g_minimumTorque = 10;
    UpdateLegacyIgnition(state, engine, piston);

    unsigned short throttle = (unsigned short)(engine->throttle_lvr_pos * 4);
    unsigned short command = Product(throttle, g_legacyPowerRange, 16) + g_legacyIdlePower;
    unsigned short mixture = state->real_mixture == 1 ? engine->mixture_lvr_pos : 0x3400;
    g_mixtureCommand = Product((unsigned short)(mixture * 4), g_legacyMixtureLimit, 16);
    engine->ff_pph_ssl = Product(mixture, command, 16);
    engine->ff_pph = engine->combustion ? Product(engine->ff_pph_ssl, g_legacyDensity, 16) : 0;
    g_legacyPower = Product((unsigned short)g_ratedHorsepower, command, 16);
    if (engine->lf_mag + engine->rt_mag != 2)
        g_legacyPower = Product(g_legacyPower, g_legacySingleMagPower, 16);

    if (state->real_mixture) {
        short lever = (short)engine->mixture_lvr_pos;
        if (lever < 1800) {
            engine->combustion = 0;
            g_legacyPower = 0;
        } else if (lever <= (short)Product((unsigned short)engine->throttle_lvr_pos, 7132, 16) &&
                   (short)piston->mixture <= (short)Product(g_legacyMixtureLimit, 7132, 16)) {
            g_legacyPower = 0;
            if (!g_legacyRpm)
                engine->combustion = 0;
        }
    }
    ApplyCarburetorHeat(state, engine, piston);
    if (!g_useLocalEngines) {
        UpdateLegacyPower(state, engine, piston);
        UpdateLegacyRpm(engine);
        UpdateLegacyOil(state, engine, piston);
        UpdateLegacyPropeller(state, engine);
    }
}

// Original: SIM1.sim 0x2200e210
// FUNCTION: SIM1 0x2200e210
unsigned short UpdateLegacyPistons()
{
    GLOBAL* state = ImportTable.global;
    g_legacyDensity = g_limitedDensity;
    UpdateLegacyPiston(&state->eng1, &g_legacyPistons[0]);
    if (state->number_of_engines >= 2) UpdateLegacyPiston(&state->eng2, &g_legacyPistons[1]);
    if (state->number_of_engines >= 3) UpdateLegacyPiston(&state->eng3, &g_legacyPistons[2]);
    if (state->number_of_engines >= 4) UpdateLegacyPiston(&state->eng4, &g_legacyPistons[3]);
    if (!g_useLocalEngines) {
        if (g_engineControlOverride)
            StartLegacyEngines();
        PublishLegacyEngines();
    }
    return g_legacyMixtureLimit;
}
