// All gauges are one translation unit: they share the constants in .rdata and the routines
// at the end. The import table is in an object of its own.
#include <windows.h>
#include <string.h>
#include <fs6/gauges.h>
#include "help_ids.h"
#include "key_events.h"
#include "resources/resource.h"

// Original: BF109e.gau 0x20b01000
// FUNCTION: BF109E 0x20b01000
BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID reserved)
{
    switch (reason) {
    case DLL_PROCESS_ATTACH:
        DisableThreadLibraryCalls(instance);
        break;
    case DLL_PROCESS_DETACH:
        break;
    }
    return TRUE;
}

#include "gauges/airspeed.c"
#include "gauges/altimeter.c"
#include "gauges/attitude.c"
#include "gauges/boost_pressure.c"
#include "gauges/clock.c"
#include "gauges/engine_temperature.c"
#include "gauges/flaps.c"
#include "gauges/fuel.c"
#include "gauges/fuel_warning.c"
#include "gauges/gear.c"
#include "gauges/heading_indicator.c"
#include "gauges/directional_gyro.c"
#include "gauges/magneto.c"
#include "gauges/oil_pressure.c"
#include "gauges/oil_temperature.c"
#include "gauges/starter.c"
#include "gauges/tachometer.c"
#include "gauges/turn_indicator.c"
#include "gauges/thrust_controls.c"

// GLOBAL: BF109E 0x20b06cf4
int g_moduleUsers;

// Original: BF109e.gau 0x20b01a50
// FUNCTION: BF109E 0x20b01a50
void ModuleInit(void)
{
    ++g_moduleUsers;
}

// Original: BF109e.gau 0x20b01a60
// FUNCTION: BF109E 0x20b01a60
void ModuleDeinit(void)
{
    --g_moduleUsers;
}

// GLOBAL: BF109E 0x20b06c58
GAUGESLINKAGE Linkage = {
    { MODULE_ID_GAUGE, ModuleInit, ModuleDeinit, 0, 0, 0 },
    {
        &airspeed_gauge,
        &altimeter_gauge,
        &attitude_gauge,
        &boost_pressure_gauge,
        &clock_gauge,
        &engine_temperature_gauge,
        &flaps_gauge,
        &fuel_gauge,
        &fuel_warning_gauge,
        &gear_gauge,
        &heading_indicator_gauge,
        &directional_gyro_gauge,
        &magneto_gauge,
        &oil_pressure_gauge,
        &oil_temperature_gauge,
        &starter_gauge,
        &tachometer_gauge,
        &turn_indicator_gauge,
        &thrust_controls_gauge,
        0
    }
};

#include "gauge_routines.c"
