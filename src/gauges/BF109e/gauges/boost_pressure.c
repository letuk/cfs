#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME boost_pressure_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* boost_pressure_elements;
extern MOUSERECT boost_pressure_mouse[];
void BoostPressureService(GAUGEHDR* gauge, int service_id, unsigned int extra_data);

// GLOBAL: BF109E 0x20b03c68
NONLINEARITY boost_pressure_scale[] = {
    { { 27, 56 }, 0.6, 0 },
    { { 12, 41 }, 0.8, 0 },
    { { 14, 19 }, 1.0, 0 },
    { { 34, 10 }, 1.2, 0 },
    { { 54, 20 }, 1.4, 0 },
    { { 56, 43 }, 1.6, 0 },
    { { 39, 57 }, 1.8, 0 }
};

// GLOBAL: BF109E 0x20b03d10
char boost_pressure_name[] = "Boost_Pressure\0";

// GLOBAL: BF109E 0x20b03d20
GAUGE_HEADER(67, boost_pressure_name, &boost_pressure_elements, boost_pressure_mouse, BoostPressureService)

// Original: BF109e.gau 0x20b011a0
// FUNCTION: BF109E 0x20b011a0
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

// GLOBAL: BF109E 0x20b03d90
FAILURE_RECORD boost_pressure_failures[] = {
    { FAIL_SYSTEM_ELECTRICAL, FAIL_ACTION_ZERO },
    { FAIL_NONE, FAIL_ACTION_NONE }
};

// Original: BF109e.gau 0x20b011f0
// FUNCTION: BF109E 0x20b011f0
double UpdateBoostPressure(ELEMENT_NEEDLE* needle)
{
    // Pounds per square foot to kilograms per square centimeter.
    double pressure = needle->source_var.var_value.n;

    pressure *= 1 / 144.0;
    pressure *= 0.0703;

    if (pressure > 1.8)
        pressure = 1.8;
    else if (pressure < 0.6)
        pressure = 0.6;
    return pressure;
}

// GLOBAL: BF109E 0x20b03da8
MAKE_NEEDLE(boost_pressure_needle, BMP_BOOST_PRESSURE_NEEDLE, 0, boost_pressure_failures,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 33, 33, 9, 6,
    RECIP_ENGINE1_MANIFOLD_PRESSURE, UpdateBoostPressure, boost_pressure_scale, 7, 8)

// GLOBAL: BF109E 0x20b03e90
ELEMENT_HEADER* boost_pressure_needles[] = { &boost_pressure_needle.header, 0 };

// GLOBAL: BF109E 0x20b03e98
MAKE_STATIC(boost_pressure_background, BMP_BOOST_PRESSURE_BACKGROUND, boost_pressure_needles,
    boost_pressure_failures, IMAGE_USE_TRANSPARENCY, 0, 0, 0)

// GLOBAL: BF109E 0x20b03ef4
ELEMENT_HEADER* boost_pressure_elements = &boost_pressure_background.header;

// GLOBAL: BF109E 0x20b03ef8
MOUSE_BEGIN(boost_pressure_mouse, HELPID_BF109_BOOST_PRESSURE, 0, 0)
MOUSE_END
