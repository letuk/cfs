#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME boost_pressure_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* boost_pressure_elements;
extern MOUSERECT boost_pressure_mouse[];
void BoostPressureService(GAUGEHDR* gauge, int service_id, unsigned int extra_data);

// GLOBAL: P51D 0x20fc3ca0
NONLINEARITY boost_pressure_scale[] = {
    { { 10, 38 }, 10, 0 },
    { { 32, 9 }, 30, 0 },
    { { 40, 53 }, 60, 0 },
    { { 12, 43 }, 75, 0 }
};

// GLOBAL: P51D 0x20fc3d00
char boost_pressure_name[] = "Boost_Pressure\0";

// GLOBAL: P51D 0x20fc3d10
GAUGE_HEADER(64, boost_pressure_name, &boost_pressure_elements, boost_pressure_mouse, BoostPressureService)

// GLOBAL: P51D 0x20fc3d80
FAILURE_RECORD boost_pressure_failures[] = {
    { FAIL_SYSTEM_ELECTRICAL, FAIL_ACTION_ZERO },
    { FAIL_NONE, FAIL_ACTION_NONE }
};

// Original: P51d.gau 0x20fc1150
// FUNCTION: P51D 0x20fc1150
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

// Original: P51d.gau 0x20fc11a0
// FUNCTION: P51D 0x20fc11a0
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

// GLOBAL: P51D 0x20fc3d98
MAKE_NEEDLE(boost_pressure_needle, BMP_BOOST_PRESSURE_NEEDLE, 0, boost_pressure_failures,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 32, 32, 11, 3,
    RECIP_ENGINE1_MANIFOLD_PRESSURE, UpdateBoostPressure, boost_pressure_scale, 4, 8)

// GLOBAL: P51D 0x20fc3e80
ELEMENT_HEADER* boost_pressure_needles[] = { &boost_pressure_needle.header, 0 };

// GLOBAL: P51D 0x20fc3e88
MAKE_STATIC(boost_pressure_background, BMP_BOOST_PRESSURE_BACKGROUND, boost_pressure_needles,
    boost_pressure_failures, IMAGE_USE_TRANSPARENCY, 0, 0, 0)

// GLOBAL: P51D 0x20fc3ee4
ELEMENT_HEADER* boost_pressure_elements = &boost_pressure_background.header;

// GLOBAL: P51D 0x20fc3ee8
MOUSE_BEGIN(boost_pressure_mouse, HELPID_P51_MANIFOLD_PRESSURE, 0, 0)
MOUSE_END
