#include "module/persistence.h"
#include "dynamics/motion.h"
#include "engine/runtime.h"

extern int g_useLocalEngines;
int SetFuelLevels(double fraction, int includeExternal);
int ConvertStarter(unsigned short* value, void* buffer, int mode);

// Module 44 interprets the location as an address, GLOBAL offset or
// record offset according to the storage class. The format determines
// whether the conversion field is a unit ID, label list or callback.
enum VariableStorage { Direct = 1, Shared = 2, Relative = 3 };
struct FlightVariable {
    const char* name;
    const void* location;
    VariableStorage storage;
    int format;
    const void* conversion;
    unsigned reserved;
};
typedef char CheckVariable[sizeof(FlightVariable) == 24 ? 1 : -1];

struct FlightFiles {
    FS6LINK header;
    void* unknown18[11];
    int (*load)(const char*, FlightVariable*, void*, void*);
    int (*save)(const char*, FlightVariable*, void*, void*);
    int (*loadDefault)(const char*, FlightVariable*, void*);
};
typedef char CheckFiles[offsetof(FlightFiles, load) == 0x44 &&
    offsetof(FlightFiles, save) == 0x48 && offsetof(FlightFiles, loadDefault) == 0x4c ? 1 : -1];

// GLOBAL: SIM1 0x22020180
FlightVariable g_flightVariables[] = {
    { "Pitch", &g_pitch, Direct, 18, 0, 0 },
    { "Bank", &g_bank, Direct, 18, 0, 0 },
    { "Heading", &g_heading, Direct, 18, 0, 0 },
    { "PVelBodyAxis", &g_bodyPitchRate, Direct, 18, 0, 0 },
    { "BVelBodyAxis", &g_bodyBankRate, Direct, 18, 0, 0 },
    { "HVelBodyAxis", &g_bodyHeadingRate, Direct, 18, 0, 0 },
    { "XVelBodyAxis", &g_bodyX, Direct, 18, 0, 0 },
    { "YVelBodyAxis", &g_bodyY, Direct, 18, 0, 0 },
    { "ZVelBodyAxis", &g_bodyZ, Direct, 18, 0, 0 },
    { "DynPres", &g_dynamicPressure, Direct, 18, 0, 0 },
    { "AGL", &g_heightAboveGround, Direct, 18, 0, 0 },
    { "SimOnGround", (void*)offsetof(GLOBAL, sim_on_ground), Shared, 6, 0, 0 },
    { "PAccBodyAxis", &g_pitchAccel, Direct, 18, 0, 0 },
    { "BAccBodyAxis", &g_bankAccel, Direct, 18, 0, 0 },
    { "HAccBodyAxis", &g_headingAccel, Direct, 18, 0, 0 },
    { "XAccBodyAxis", &g_accelX, Direct, 18, 0, 0 },
    { "YAccBodyAxis", &g_accelY, Direct, 18, 0, 0 },
    { "ZAccBodyAxis", &g_accelZ, Direct, 18, 0, 0 },
    { "PVelWorld", &g_worldPitchRate, Direct, 18, 0, 0 },
    { "BVelWorld", &g_worldBankRate, Direct, 18, 0, 0 },
    { "HVelWorld", &g_worldHeadingRate, Direct, 18, 0, 0 },
    { "XVelWorld", &g_worldX, Direct, 18, 0, 0 },
    { "YVelWorld", &g_worldY, Direct, 18, 0, 0 },
    { "ZVelWorld", &g_worldZ, Direct, 18, 0, 0 },
    { "IceAccum", &g_airframeIce, Direct, 18, 0, 0 },
    { 0 }
};

// GLOBAL: SIM1 0x220203f0
FlightVariable g_engineVariables[] = {
    { "ThrottleLever", (void*)offsetof(ENG, throttle_lvr_pos), Relative, 21, (void*)83, 0 },
    { "PropellerLever", (void*)offsetof(ENG, propeller_lvr_pos), Relative, 21, (void*)83, 0 },
    { "MixtureLever", (void*)offsetof(ENG, mixture_lvr_pos), Relative, 21, (void*)83, 0 },
    { "StarterSwitch", (void*)offsetof(ENG, starter), Relative, 1, (void*)ConvertStarter, 0 },
    { "Combustion", (void*)offsetof(ENG, combustion), Relative, 7, 0, 0 },
    { "N1RPM", (void*)offsetof(ENG, n1_rpm), Relative, 21, (void*)83, 0 },
    { "N2RPM", (void*)offsetof(ENG, n2_rpm), Relative, 21, (void*)83, 0 },
    { "FuelFlow", (void*)offsetof(ENG, ff_pph), Relative, 21, (void*)83, 0 },
    { "FuelFlowStandard", (void*)offsetof(ENG, ff_pph_ssl), Relative, 21, (void*)83, 0 },
    { "Torque", (void*)offsetof(ENG, torque), Relative, 4, 0, 0 },
    { "AbsorbedTorque", (void*)offsetof(ENG, absorbed_torque), Relative, 4, 0, 0 },
    { "Thrust", (void*)offsetof(ENG, thrust_lbs), Relative, 5, 0, 0 },
    { "BladeAngle", (void*)offsetof(ENG, blade_angle_pdeg), Relative, 21, (void*)14, 0 },
    { "LeftMagneto", (void*)offsetof(ENG, lf_mag), Relative, 7, 0, 0 },
    { "RightMagneto", (void*)offsetof(ENG, rt_mag), Relative, 7, 0, 0 },
    { "AntiIce", (void*)offsetof(ENG, anti_ice), Relative, 7, 0, 0 },
    { "EPRBug", (void*)offsetof(ENG, epr_bug_pos), Relative, 21, (void*)83, 0 },
    // Both bug entries use offset 0x28 in the original table.
    { "EGTBug", (void*)offsetof(ENG, epr_bug_pos), Relative, 21, (void*)83, 0 },
    { "OilTemp", (void*)offsetof(ENG, oil_tmp), Relative, 4, 0, 0 },
    { "OilPressure", (void*)offsetof(ENG, oil_prs), Relative, 4, 0, 0 },
    { "EPR", (void*)offsetof(ENG, epr), Relative, 4, 0, 0 },
    { "EGT", (void*)offsetof(ENG, egt_degC), Relative, 4, 0, 0 },
    { "ManifoldPressure", (void*)offsetof(ENG, manifold_pressure), Relative, 4, 0, 0 },
    { 0 }
};

// GLOBAL: SIM1 0x22020630
VariableLabel g_turbineStarters[] = {
    { 0, "Off" }, { 1, "Start" }, { 2, "Gen" }, { -1, 0 }
};
// GLOBAL: SIM1 0x22020650
VariableLabel g_pistonStarters[] = {
    { 0, "Off" }, { 1, "Right" }, { 2, "Left" }, { 3, "Both" }, { 4, "Start" }, { -1, 0 }
};
// GLOBAL: SIM1 0x22020680
VariableLabel g_tankSelectors[] = {
    { 0, "Off" }, { 1, "All" }, { 2, "Left" }, { 3, "Right" },
    { 4, "Left Aux" }, { 5, "Right Aux" }, { 6, "Center" },
    { 12, "Crossfeed Left to Right" }, { 13, "Crossfeed Right to Left" }, { -1, 0 }
};
// GLOBAL: SIM1 0x220206d0
FlightVariable g_fuelVariables[] = {
    { "TankSelector", (void*)offsetof(GLOBAL, fuel_tank_selector), Shared, 17, g_tankSelectors, 0 },
    { "Center", (void*)offsetof(GLOBAL, fuel_tanks.center), Shared, 21, (void*)86, 0 },
    { "LeftMain", (void*)offsetof(GLOBAL, fuel_tanks.left_main), Shared, 21, (void*)86, 0 },
    { "RightMain", (void*)offsetof(GLOBAL, fuel_tanks.right_main), Shared, 21, (void*)86, 0 },
    { "LeftAux", (void*)offsetof(GLOBAL, fuel_tanks.left_aux), Shared, 21, (void*)86, 0 },
    { "RightAux", (void*)offsetof(GLOBAL, fuel_tanks.right_aux), Shared, 21, (void*)86, 0 },
    { "LeftTip", (void*)offsetof(GLOBAL, fuel_tanks.left_tip), Shared, 21, (void*)86, 0 },
    { "RightTip", (void*)offsetof(GLOBAL, fuel_tanks.right_tip), Shared, 21, (void*)86, 0 },
    { "Center 2", (void*)offsetof(GLOBAL, fuel_tanks.center2), Shared, 21, (void*)86, 0 },
    { "Center 3", (void*)offsetof(GLOBAL, fuel_tanks.center3), Shared, 21, (void*)86, 0 },
    { "External 1", (void*)offsetof(GLOBAL, fuel_tanks.external1), Shared, 21, (void*)86, 0 },
    { "External 2", (void*)offsetof(GLOBAL, fuel_tanks.external2), Shared, 21, (void*)86, 0 },
    { 0 }
};

// Original: SIM1.sim 0x22015040
// FUNCTION: SIM1 0x22015040
int ConvertStarter(unsigned short* value, void* buffer, int mode)
{
    unsigned setting = *value;
    FlightUtilities* utilities = (FlightUtilities*)ImportTable.remaining[8].linkage;
    const VariableLabel* labels = ImportTable.global->engine_type == 1 ?
        g_turbineStarters : g_pistonStarters;
    int result = utilities->convertLabel(labels, &setting, buffer, mode);
    *value = (unsigned short)setting;
    return result;
}

// Original: SIM1.sim 0x22014c80
// FUNCTION: SIM1 0x22014c80
void LoadFlightVariables(void* file)
{
    ImportTable.global->sim_on_ground = 0;
    FlightFiles* files = (FlightFiles*)ImportTable.remaining[3].linkage;
    int result = file ? files->load("SimVars", g_flightVariables, 0, file) :
        files->loadDefault("SimVars", g_flightVariables, 0);
    if (!result) {
        g_rawPitch = (unsigned)(g_pitch * g_scale65535 * g_angleUnitsPerRadian);
        g_rawBank = (unsigned)(g_bank * g_scale65535 * g_angleUnitsPerRadian);
        g_rawHeading = (unsigned)(g_heading * g_scale65535 * g_angleUnitsPerRadian);
        RefreshFlightAngles();
    }
}

// Original: SIM1.sim 0x22014d30
// FUNCTION: SIM1 0x22014d30
void SaveFlightVariables(void* file)
{
    ((FlightFiles*)ImportTable.remaining[3].linkage)->save("SimVars", g_flightVariables, 0, file);
}

// Original: SIM1.sim 0x22014d50
// FUNCTION: SIM1 0x22014d50
void LoadEngineVariables(void* file)
{
    FlightFiles* files = (FlightFiles*)ImportTable.remaining[3].linkage;
    if (file) {
        files->load("Engine.1", g_engineVariables, &ImportTable.global->eng1, file);
        files->load("Engine.2", g_engineVariables, &ImportTable.global->eng2, file);
        files->load("Engine.3", g_engineVariables, &ImportTable.global->eng3, file);
        files->load("Engine.4", g_engineVariables, &ImportTable.global->eng4, file);
    } else {
        files->loadDefault("Engine.1", g_engineVariables, &ImportTable.global->eng1);
        files->loadDefault("Engine.2", g_engineVariables, &ImportTable.global->eng2);
        files->loadDefault("Engine.3", g_engineVariables, &ImportTable.global->eng3);
        files->loadDefault("Engine.4", g_engineVariables, &ImportTable.global->eng4);
    }
    if (!ImportTable.global->engine_type && g_useLocalEngines) {
        g_engine1.magneto1 = ImportTable.global->eng1.lf_mag;
        g_engine1.magneto2 = ImportTable.global->eng1.rt_mag;
        g_engine2.magneto1 = ImportTable.global->eng2.lf_mag;
        g_engine2.magneto2 = ImportTable.global->eng2.rt_mag;
        g_engine3.magneto1 = ImportTable.global->eng3.lf_mag;
        g_engine3.magneto2 = ImportTable.global->eng3.rt_mag;
        g_engine4.magneto1 = ImportTable.global->eng4.lf_mag;
        g_engine4.magneto2 = ImportTable.global->eng4.rt_mag;
    }
}

// Original: SIM1.sim 0x22014f00
// FUNCTION: SIM1 0x22014f00
void SaveEngineVariables(void* file)
{
    if (!ImportTable.global->engine_type && g_useLocalEngines) {
        ImportTable.global->eng1.lf_mag = (unsigned short)g_engine1.magneto1;
        ImportTable.global->eng1.rt_mag = (unsigned short)g_engine1.magneto2;
        ImportTable.global->eng2.lf_mag = (unsigned short)g_engine2.magneto1;
        ImportTable.global->eng2.rt_mag = (unsigned short)g_engine2.magneto2;
        ImportTable.global->eng3.lf_mag = (unsigned short)g_engine3.magneto1;
        ImportTable.global->eng3.rt_mag = (unsigned short)g_engine3.magneto2;
        ImportTable.global->eng4.lf_mag = (unsigned short)g_engine4.magneto1;
        ImportTable.global->eng4.rt_mag = (unsigned short)g_engine4.magneto2;
    }
    FlightFiles* files = (FlightFiles*)ImportTable.remaining[3].linkage;
    files->save("Engine.1", g_engineVariables, &ImportTable.global->eng1, file);
    files->save("Engine.2", g_engineVariables, &ImportTable.global->eng2, file);
    files->save("Engine.3", g_engineVariables, &ImportTable.global->eng3, file);
    files->save("Engine.4", g_engineVariables, &ImportTable.global->eng4, file);
}

// Original: SIM1.sim 0x220150c0
// FUNCTION: SIM1 0x220150c0
void LoadFuelVariables(void* file)
{
    SetFuelLevels(0.0, 0);
    FlightFiles* files = (FlightFiles*)ImportTable.remaining[3].linkage;
    if (file)
        files->load("Fuel", g_fuelVariables, 0, file);
    else
        files->loadDefault("Fuel", g_fuelVariables, 0);
}

// Original: SIM1.sim 0x22015110
// FUNCTION: SIM1 0x22015110
void SaveFuelVariables(void* file)
{
    ((FlightFiles*)ImportTable.remaining[3].linkage)->save("Fuel", g_fuelVariables, 0, file);
}
