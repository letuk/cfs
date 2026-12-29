#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME boost_pressure_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* boost_pressure_elements;
extern MOUSERECT boost_pressure_mouse[];
void BoostPressureService(GAUGEHDR* gauge, int service_id, unsigned int extra_data);

// GLOBAL: FW190A 0x20cb3c80
NONLINEARITY boost_pressure_scale[] = {
    { { 27, 53 }, 0.6, 0 },
    { { 15, 41 }, 0.8, 0 },
    { { 17, 21 }, 1, 0 },
    { { 33, 13 }, 1.2, 0 },
    { { 48, 22 }, 1.4, 0 },
    { { 52, 40 }, 1.6, 0 },
    { { 38, 55 }, 1.8, 0 }
};

// GLOBAL: FW190A 0x20cb3d28
char boost_pressure_name[] = "Boost_Pressure\0";

// GLOBAL: FW190A 0x20cb3d38
GAUGE_HEADER(66, boost_pressure_name, &boost_pressure_elements, boost_pressure_mouse, BoostPressureService)

// Original: FW190a.gau 0x20cb11a0
// FUNCTION: FW190A 0x20cb11a0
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

// GLOBAL: FW190A 0x20cb3da8
FAILURE_RECORD boost_pressure_failures[] = {
    { FAIL_SYSTEM_ELECTRICAL, FAIL_ACTION_ZERO },
    { FAIL_NONE, FAIL_ACTION_NONE }
};

// Original: FW190a.gau 0x20cb11f0
// FUNCTION: FW190A 0x20cb11f0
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

// GLOBAL: FW190A 0x20cb3dc0
MAKE_NEEDLE(boost_pressure_needle, BMP_BOOST_PRESSURE_NEEDLE, 0, boost_pressure_failures,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 32, 32, 9, 5,
    RECIP_ENGINE1_MANIFOLD_PRESSURE, UpdateBoostPressure, boost_pressure_scale, 7, 8)

// GLOBAL: FW190A 0x20cb3ea8
ELEMENT_HEADER* boost_pressure_needles[] = { &boost_pressure_needle.header, 0 };

// GLOBAL: FW190A 0x20cb3eb0
MAKE_STATIC(boost_pressure_background, BMP_BOOST_PRESSURE_BACKGROUND, boost_pressure_needles,
    boost_pressure_failures, IMAGE_USE_TRANSPARENCY, 0, 0, 0)

// GLOBAL: FW190A 0x20cb3f0c
ELEMENT_HEADER* boost_pressure_elements = &boost_pressure_background.header;

// GLOBAL: FW190A 0x20cb3f10
MOUSE_BEGIN(boost_pressure_mouse, HELPID_FW190A_BOOST_PRESSURE, 0, 0)
MOUSE_END
