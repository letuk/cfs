#include "runtime.h"
#include "fixed.h"
#include "dynamics/tables.h"
#include "aircraft/parameters.h"

extern unsigned short g_machUnits, g_legacyRpm;
extern unsigned g_ratedThrust;
extern int g_stepTicks, g_engineControlOverride;
extern double g_inverse16384;
void ToggleAutoStart(int);
int DistanceFromSquare(__int64 squared);

extern int g_flameoutAltitude;
extern unsigned g_reverseThrottleScale;
extern unsigned short g_throttleRange;
extern unsigned short g_idleCommand;
extern short g_fuelResponse;
extern unsigned short g_flowScale;
extern short g_n1ByFlow[17];
extern short g_starterDrive;
extern short g_n1Response;
extern short g_starterCutoff;
extern short g_airByN1[17];
extern unsigned short g_coreFraction;
extern short g_eprByN1[17];
extern short g_n2ByN1[17];
extern short g_pressureByN2[17];
extern short g_n2Response;
extern short g_temperatureByEpr[17];
extern unsigned short g_temperatureScale;
extern unsigned short g_egtScale;
extern unsigned g_pressureScale;
extern short g_oilHeatOffset;
extern unsigned short g_oilHeatGain;
extern short g_turbineOilPressureOffset;
extern unsigned short g_turbineOilPressureGain;
extern unsigned short g_turbineLimit;

// Original global scratch area shared by all four engines. The two
// pressure and temperature ratios and their products use 16 fraction bits.
#pragma pack(push, 2)
struct TurbineState {
    unsigned short mach, oilHeat, oilPressure;
    short pressureLoss;
    unsigned short leakRate, excessHeat;
    unsigned short n1, correctedN1, flow, correctedFlow;
    unsigned short correctedAir, air, epr, fanPressure;
    unsigned short n2, targetN2, correctedN2, temperature;
    unsigned short correctedEgt, egt, adjustedMach, unused2a;
    short fanSpeed, coreSpeed;
    unsigned unused30;
    unsigned short machFactor, pressureFactor;
    unsigned ramPressure, ramTemperature, ambientPressure, ambientTemperature;
    unsigned totalTemperature, rootTemperature, totalPressure;
    unsigned short coreAir, fanAir, coreThrust, fanThrust;
    unsigned short n1Percent, n2Percent, flowGauge, temperatureGauge, airGauge;
    unsigned hydraulicScale, hydraulicBase, hydraulicResponse;
    unsigned vibrationScale, vibrationBase;
};
#pragma pack(pop)
typedef char CheckTurbineState[offsetof(TurbineState, ramPressure) == 0x38 &&
    offsetof(TurbineState, hydraulicScale) == 0x66 && sizeof(TurbineState) == 0x7a ? 1 : -1];

// GLOBAL: SIM1 0x2201d4d0
TurbineState g_turbine = {
    0, 0, 0, 0, 512, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0,
    11069, 9520, 100000, 20000, 1800
};
// GLOBAL: SIM1 0x220219b4
unsigned g_turbineFlowFactor;

// GLOBAL: SIM1 0x2201d54c
short g_pressureByMach[17] = {
    -1, -1803, -6842, -14156, -22544, -30915, 27025, 20594, 15418,
    11406, 8376, 6129, 4483, 3284, 2415, 1784, 1326
};
// GLOBAL: SIM1 0x2201d56e
short g_factorByMach[17] = {
    0, 262, 1048, 2359, 4194, 6553, 9437, 12845, 16777,
    21233, 26214, 31718, -27788, -21235, -14157, -6555, -1
};

// Reconstruction helper for bounded changes to fuel flow and spool speed.
static int SpoolChange(int error, short response, int limit)
{
    int change = (short)error * response >> 16;
    return max(-limit, min(limit, change));
}

// Original: SIM1.sim 0x2200bd9e
// FUNCTION: SIM1 0x2200bd9e
unsigned TurbineRoot(unsigned value)
{
    // The original uses the same FILD, FSQRT and FISTP sequence.
    return DistanceFromSquare(value);
}

// Reconstruction helper for the two pressure streams at 0x2200b978
// and 0x2200ba5b. The original keeps both velocity estimates.
static unsigned short StreamThrust(unsigned pressure, unsigned air, short& speed, int core)
{
    TurbineState& t = g_turbine;
    unsigned ratio = (0x8440000 / t.pressureFactor) * g_pressureScale * 2;
    unsigned head = (unsigned)(((unsigned __int64)ratio * pressure >> 16) / 0x2800);
    int ramSpeed = 3572 * t.adjustedMach >> 16;
    int estimate = 29 * TurbineRoot(head - 2116) - ramSpeed;
    speed = (short)(core && estimate < 0 ? 0 : estimate);

    unsigned expansion = Product(pressure, t.ramPressure, 4);
    expansion = Product(expansion, 2 * g_pressureScale, 16);
    expansion = Product(expansion, 0xcccd, 25);
    int velocity = TurbineRoot(Product(expansion - 65536, 0x1b3384, 16)) - ramSpeed;
    if (velocity < 0)
        velocity = 0;
    unsigned force = (unsigned)((unsigned __int64)(air * velocity) * 6 / 193);
    return (unsigned short)Product(force, t.totalPressure, 16);
}

// Original: SIM1.sim 0x2200be23
// FUNCTION: SIM1 0x2200be23
void CopyTurbineOutput(ENG* engine, RuntimeEngine* runtime)
{
    runtime->thrust = engine->thrust_lbs;
    runtime->turbineCombustion = (float)(short)engine->combustion;
    runtime->slipstream = 0.0;
    runtime->throttle = engine->throttle_lvr_pos * g_inverse16384;
}

// Original: SIM1.sim 0x2200bdbc
// FUNCTION: SIM1 0x2200bdbc
void PublishTurbineOutputs()
{
    GLOBAL* state = ImportTable.global;
    CopyTurbineOutput(&state->eng1, &g_engine1);
    if (state->number_of_engines >= 2) CopyTurbineOutput(&state->eng2, &g_engine2);
    if (state->number_of_engines >= 3) CopyTurbineOutput(&state->eng3, &g_engine3);
    if (state->number_of_engines >= 4) CopyTurbineOutput(&state->eng4, &g_engine4);
}

// Original: SIM1.sim 0x2200beaa
// FUNCTION: SIM1 0x2200beaa
void StartTurbine(ENG* engine)
{
    engine->mixture_lvr_pos = 16383;
    engine->starter = 1;
    engine->combustion = 1;
}

// Original: SIM1.sim 0x2200be49
// FUNCTION: SIM1 0x2200be49
void StartTurbines()
{
    GLOBAL* state = ImportTable.global;
    StartTurbine(&state->eng1);
    if (state->number_of_engines >= 2) StartTurbine(&state->eng2);
    if (state->number_of_engines >= 3) StartTurbine(&state->eng3);
    if (state->number_of_engines >= 4) StartTurbine(&state->eng4);
    PublishTurbineOutputs();
    ToggleAutoStart(1);
}

// Original: SIM1.sim 0x2200b5d6
// FUNCTION: SIM1 0x2200b5d6
void UpdateTurbine(ENG* engine)
{
    GLOBAL* state = ImportTable.global;
    TurbineState& t = g_turbine;
    engine->rpm_scaler = 65535;
    engine->combustion = !(state->real_flameout &&
                           (unsigned)state->plane0time.alt.i > (unsigned)g_flameoutAltitude) &&
                         (engine->fuel_vars.fuel_available || !state->real_eng_stop) &&
                         engine->mixture_lvr_pos >= 8192 &&
                         (engine->starter == 1 || engine->combustion == 1);

    int throttle = engine->throttle_lvr_pos;
    if (throttle < 0)
        throttle = (unsigned short)((-throttle * g_reverseThrottleScale) >> 13);
    short command = short(g_idleCommand + ((unsigned)throttle * g_throttleRange >> 16));
    int error = SaturateWord(command - (short)engine->n1_rpm);
    int change = SpoolChange(error, g_fuelResponse, 6000);
    int flow = (short)((engine->ff_pph << 8) / g_flowScale);
    t.flow = engine->combustion ? max(0, SaturateWord(flow + change)) : 0;
    engine->ff_pph = (unsigned short)min(65535u, ((unsigned)t.flow * g_flowScale) >> 8);
    engine->ff_pph_actual = Product(g_ratedThrust,
        Product(engine->ff_pph, g_turbineFlowFactor, 26), 8);

    unsigned correction = Product(t.totalPressure, t.rootTemperature, 16);
    unsigned corrected = (unsigned)(((unsigned __int64)t.flow << 16) / correction);
    engine->ff_pph_ssl = t.correctedFlow = (unsigned short)min(corrected, 32767u);
    t.correctedN1 = LookupFixed16(g_n1ByFlow, t.correctedFlow * 2);
    unsigned target = (t.correctedN1 * t.rootTemperature) >> 16;
    error = SaturateWord((int)min(target, 32767u) - (short)engine->n1_rpm);
    if (engine->starter == 1)
        error = SaturateWord(error + g_starterDrive);
    change = SpoolChange(error, g_n1Response, 6000);
    t.n1 = engine->n1_rpm = max(0, SaturateWord((short)engine->n1_rpm + change));
    if (engine->starter == 1 && (short)engine->n1_rpm >= g_starterCutoff)
        engine->starter = 0;

    unsigned short airflow = LookupFixed16(g_airByN1, t.correctedN1 * 2);
    t.correctedAir = airflow * 640 >> 16;
    t.air = (unsigned short)min(32767u, (unsigned)((unsigned __int64)t.correctedAir *
                                                  t.totalPressure / t.rootTemperature));
    t.coreAir = t.correctedAir * g_coreFraction >> 16;
    t.fanAir = t.correctedAir - t.coreAir;
    t.epr = engine->epr = LookupFixed16(g_eprByN1, t.correctedN1 * 2);
    t.correctedN2 = LookupFixed16(g_n2ByN1, engine->combustion ? t.correctedN1 * 2 : 0);
    t.fanPressure = LookupFixed16(g_pressureByN2, t.correctedN2 * 2);
    t.targetN2 = (unsigned short)((t.correctedN2 * t.rootTemperature) >> 16);
    engine->n2_rpm += SpoolChange(t.targetN2 - engine->n2_rpm, g_n2Response, 1500);
    t.n2 = engine->n2_rpm;

    int temperature = 0;
    if (engine->combustion) {
        t.correctedEgt = LookupFixed16(g_temperatureByEpr, engine->epr);
        t.egt = (unsigned short)((t.correctedEgt * t.totalTemperature) >> 16);
        temperature = max(0, (int)(short)(t.egt - (273 << 16) / g_temperatureScale));
    }
    engine->egt_degC = (unsigned short)min(32767, temperature * g_egtScale >> 8);

    t.coreThrust = StreamThrust(t.epr, t.coreAir, t.coreSpeed, 1);
    t.fanThrust = StreamThrust(t.fanPressure, t.fanAir, t.fanSpeed, 0);
    engine->thrust_lbs = Product(t.coreThrust + t.fanThrust, g_ratedThrust, 8);
    if (engine->throttle_lvr_pos < 0)
        engine->thrust_lbs = -engine->thrust_lbs;

    g_legacyRpm = (unsigned short)(((unsigned)t.n1 * g_n1Scale) >> 16);
    int heat = g_legacyRpm;
    if (engine->combustion)
        heat = min(32767, heat + g_oilHeatOffset);
    t.oilHeat = (unsigned short)min(32767u, (unsigned short)heat * (unsigned)g_oilHeatGain);
    t.excessHeat = state->emergency & 1 ? min(0x6000, t.excessHeat + 100) : 0;
    int heatTarget = min(32767, t.oilHeat + t.excessHeat);
    engine->oil_tmp += (short)(heatTarget - engine->oil_tmp) * 64 >> 16;

    int pressure = g_legacyRpm;
    if (engine->combustion)
        pressure = SaturateWord(pressure + g_turbineOilPressureOffset);
    t.oilPressure = (unsigned short)min(32767u, (unsigned short)pressure * (unsigned)g_turbineOilPressureGain);
    t.pressureLoss = state->emergency & 2 ? SaturateWord(t.pressureLoss - t.leakRate) : 0;
    int pressureTarget = max(0, SaturateWord(t.oilPressure + t.pressureLoss));
    engine->oil_prs += (short)(pressureTarget - engine->oil_prs) * 5120 >> 16;
    if (!engine->oil_prs)
        engine->combustion = 0;
    if (state->emergency & 2)
        engine->oil_quantity = max(0L, (long)engine->oil_quantity - ((t.leakRate * g_stepTicks) >> 15));
    else
        engine->oil_quantity = 16383;

    t.airGauge = t.air;
    t.n1Percent = t.n1 * 400 >> 16;
    t.n2Percent = t.n2 * 400 >> 16;
    t.temperatureGauge = max(0, (t.temperature * 4000 >> 16) - 273);
    t.flowGauge = t.flow * 7440 >> 16;

    engine->hydraulic_quantity = 16383;
    int hydraulic = Product(t.n2, t.hydraulicScale, 16) + t.hydraulicBase;
    int delta = hydraulic - engine->hydraulic_pressure;
    delta = (int)((__int64)delta * t.hydraulicResponse >> 16);
    engine->hydraulic_pressure += (int)((__int64)delta * g_stepTicks >> 15);
    engine->engine_vibration = Product(t.n1, t.vibrationScale, 16) + t.vibrationBase;
}

// Original: SIM1.sim 0x2200b450
// FUNCTION: SIM1 0x2200b450
unsigned UpdateTurbines()
{
    GLOBAL* state = ImportTable.global;
    TurbineState& t = g_turbine;
    t.mach = g_machUnits;
    if (t.mach > 0x6aaa)
        t.mach = 0x6aaa + ((t.mach - 0x6aaa) >> 2);
    t.adjustedMach = t.mach;
    t.machFactor = LookupFixed16(g_factorByMach, t.adjustedMach);
    t.pressureFactor = LookupFixed16(g_pressureByMach, t.adjustedMach);

    unsigned kelvin = state->ambient_temp_degC + 0x11126;
    t.ramTemperature = 65536 + Product((unsigned)t.mach * t.mach, 0x20c4a, 32);
    t.totalTemperature = (unsigned)((unsigned __int64)kelvin * t.ramTemperature / 0x12026);
    t.rootTemperature = TurbineRoot(t.totalTemperature) << 8;
    t.ramPressure = TurbineRoot(t.ramTemperature) << 8;
    for (int i = 0; i < 3; ++i)
        t.ramPressure = Product(t.ramPressure, t.ramTemperature, 16);
    t.totalPressure = (unsigned)((unsigned __int64)t.ramPressure * state->ambient_pres_mbar / 0x3f5b);
    t.ambientPressure = (int)(state->ambient_pres_mbar << 16) / 0x3f5b;
    t.ambientTemperature = (unsigned)(((unsigned __int64)kelvin << 16) / 0x12026);

    UpdateTurbine(&state->eng1);
    if (state->number_of_engines >= 2) UpdateTurbine(&state->eng2);
    if (state->number_of_engines >= 3) UpdateTurbine(&state->eng3);
    if (state->number_of_engines >= 4) UpdateTurbine(&state->eng4);
    if (g_engineControlOverride)
        StartTurbines();
    PublishTurbineOutputs();
    return g_turbineLimit >> 2;
}
