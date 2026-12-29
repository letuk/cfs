#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME boost_pressure_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* boost_pressure_elements;
extern MOUSERECT boost_pressure_mouse[];
void BoostPressureService(GAUGEHDR* gauge, int service_id, unsigned int extra_data);

// Inches of mercury.
// GLOBAL: P47D 0x20ec3cb8
NONLINEARITY boost_pressure_scale[] = {
    { { 10, 40 }, 10, 0 },
    { { 32, 8 }, 30, 0 },
    { { 43, 57 }, 60, 0 },
    { { 11, 47 }, 75, 0 }
};

// GLOBAL: P47D 0x20ec3d18
char boost_pressure_name[] = "Boost_Pressure\0";

// GLOBAL: P47D 0x20ec3d28
GAUGE_HEADER(67, boost_pressure_name, &boost_pressure_elements, boost_pressure_mouse, BoostPressureService)

// GLOBAL: P47D 0x20ec3d98
FAILURE_RECORD boost_pressure_failures[] = {
    { FAIL_SYSTEM_ELECTRICAL, FAIL_ACTION_ZERO },
    { FAIL_NONE, FAIL_ACTION_NONE }
};

// Original: P47d.gau 0x20ec1150
// FUNCTION: P47D 0x20ec1150
void BoostPressureService(GAUGEHDR* gauge, int service_id, unsigned int extra_data)
{
    switch (service_id) {
    case PANEL_SERVICE_PRE_INSTALL:
        if (gauge->parameters && strstr(_strupr(gauge->parameters), "BACKGROUND")) {
            // The alternate bitmap ID is absent from the retail resource table.
            (*gauge->elements_list)->resource_id = 26080;
        }
        break;
    }
}

// Original: P47d.gau 0x20ec11a0
// FUNCTION: P47D 0x20ec11a0
double UpdateBoostPressure(ELEMENT_NEEDLE* needle)
{
    // One atmosphere is 2116.2 pounds per square foot or 29.92 inches of mercury.
    double pressure = needle->source_var.var_value.n * (29.92 / 2116.2);

    if (pressure > 75)
        pressure = 75;
    else if (pressure < 10)
        pressure = 10;
    return pressure;
}

// GLOBAL: P47D 0x20ec3db0
MAKE_NEEDLE(boost_pressure_needle, BMP_BOOST_PRESSURE_NEEDLE, 0, boost_pressure_failures,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 33, 33, 13, 4,
    RECIP_ENGINE1_MANIFOLD_PRESSURE, UpdateBoostPressure, boost_pressure_scale, 4, 8)

// GLOBAL: P47D 0x20ec3e98
ELEMENT_HEADER* boost_pressure_needles[] = { &boost_pressure_needle.header, 0 };

// GLOBAL: P47D 0x20ec3ea0
MAKE_STATIC(boost_pressure_background, BMP_BOOST_PRESSURE_BACKGROUND, boost_pressure_needles, boost_pressure_failures,
    IMAGE_USE_TRANSPARENCY, 0, 0, 0)

// GLOBAL: P47D 0x20ec3efc
ELEMENT_HEADER* boost_pressure_elements = &boost_pressure_background.header;

// GLOBAL: P47D 0x20ec3f00
MOUSE_BEGIN(boost_pressure_mouse, HELPID_P47_MANIFOLD_PRESSURE, 0, 0)
MOUSE_END
