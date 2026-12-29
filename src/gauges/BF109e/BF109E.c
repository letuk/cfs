// All gauges are one translation unit: they share the constants in .rdata and the routines
// at the end. The import table is in an object of its own.
#include <windows.h>
#include <string.h>
#include <fs6/gauges.h>
#include "../common/help_ids.h"
#include "../common/key_events.h"
#include "resources/resource.h"

#include "../common/entry_point.c"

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

#include "../common/module_users.c"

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

#include "../common/gauge_routines.c"
