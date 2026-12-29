#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME oil_temperature_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* oil_temperature_elements;
extern MOUSERECT oil_temperature_mouse[];

// Degrees Celsius.
// GLOBAL: BF109E 0x20b05be8
NONLINEARITY oil_temperature_scale[] = {
    { { 11, 22 }, 0, 0 },
    { { 45, 21 }, 160, 0 }
};

// GLOBAL: BF109E 0x20b05c18
char oil_temperature_name[] = "Oil_Temperature\0";

// GLOBAL: BF109E 0x20b05c30
GAUGE_HEADER(58, oil_temperature_name, &oil_temperature_elements, oil_temperature_mouse, 0)

// GLOBAL: BF109E 0x20b05ca0
FAILURE_RECORD oil_temperature_failures[] = {
    { FAIL_SYSTEM_ELECTRICAL, FAIL_ACTION_ZERO },
    { FAIL_GAUGE_FUEL_INDICATORS, FAIL_ACTION_FREEZE },
    { FAIL_NONE, FAIL_ACTION_NONE }
};

// Original: BF109e.gau 0x20b01800
// FUNCTION: BF109E 0x20b01800
double UpdateOilTemperature(MODULE_VAR* variable)
{
    double temperature = variable->var_value.n;

    temperature -= 459.7;
    temperature -= 32;
    temperature *= 0.55556;

    if (temperature > 160)
        temperature = 160;
    else if (temperature < 0)
        temperature = 0;
    return temperature;
}

// GLOBAL: BF109E 0x20b05cc8
ELEMENT_NEEDLE oil_temperature_needle = {
    ELEMENT_START(ELEMENT_TYPE_NEEDLE, BMP_OIL_TEMPERATURE_NEEDLE, 28, 45, -11, 2,
        0, oil_temperature_failures, IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0),
    { RECIP_ENGINE1_OIL_TEMP_DEGR }, UpdateOilTemperature, 0, 0, 0,
    { 30, 2 }, oil_temperature_scale, 2, 6
};

// GLOBAL: BF109E 0x20b05db0
ELEMENT_HEADER* oil_temperature_needles[] = { &oil_temperature_needle.header, 0 };

// GLOBAL: BF109E 0x20b05db8
MAKE_STATIC(oil_temperature_background, BMP_OIL_TEMPERATURE_BACKGROUND, oil_temperature_needles, oil_temperature_failures,
    IMAGE_USE_TRANSPARENCY, 0, 0, 0)

// GLOBAL: BF109E 0x20b05e14
ELEMENT_HEADER* oil_temperature_elements = &oil_temperature_background.header;

// GLOBAL: BF109E 0x20b05e18
MOUSE_BEGIN(oil_temperature_mouse, HELPID_BF109_OIL_TEMP, 0, 0)
MOUSE_END
