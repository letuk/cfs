#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME oil_temperature_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* oil_temperature_elements;
extern MOUSERECT oil_temperature_mouse[];

// Degrees Celsius.
// GLOBAL: FW190A 0x20cb55b8
NONLINEARITY oil_temperature_scale[] = {
    { { 10, 22 }, 0, 0 },
    { { 28, 15 }, 100, 0 },
    { { 45, 23 }, 200, 0 }
};

// GLOBAL: FW190A 0x20cb5600
char oil_temperature_name[] = "Oil_Temperature\0";

// GLOBAL: FW190A 0x20cb5618
GAUGE_HEADER(56, oil_temperature_name, &oil_temperature_elements, oil_temperature_mouse, 0)

// GLOBAL: FW190A 0x20cb5688
FAILURE_RECORD oil_temperature_failures[] = {
    { FAIL_SYSTEM_ELECTRICAL, FAIL_ACTION_ZERO },
    { FAIL_GAUGE_FUEL_INDICATORS, FAIL_ACTION_FREEZE },
    { FAIL_NONE, FAIL_ACTION_NONE }
};

// Original: FW190a.gau 0x20cb1550
// FUNCTION: FW190A 0x20cb1550
double UpdateOilTemperature(MODULE_VAR* variable)
{
    double temperature = variable->var_value.n;

    temperature -= 459.7;
    temperature -= 32;
    temperature *= 0.55556;

    if (temperature > 200)
        temperature = 200;
    else if (temperature < 0)
        temperature = 0;
    return temperature;
}

// GLOBAL: FW190A 0x20cb56b0
ELEMENT_NEEDLE oil_temperature_needle = {
    ELEMENT_START(ELEMENT_TYPE_NEEDLE, BMP_OIL_TEMPERATURE_NEEDLE, 28, 42, -12, 2,
        0, oil_temperature_failures, IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0),
    { RECIP_ENGINE1_OIL_TEMP_DEGR }, UpdateOilTemperature, 0, 0, 0,
    { 20, 2 }, oil_temperature_scale, 3, 6
};

// GLOBAL: FW190A 0x20cb5798
ELEMENT_HEADER* oil_temperature_needles[] = { &oil_temperature_needle.header, 0 };

// GLOBAL: FW190A 0x20cb57a0
MAKE_STATIC(oil_temperature_background, BMP_OIL_TEMPERATURE_BACKGROUND, oil_temperature_needles, oil_temperature_failures,
    IMAGE_USE_TRANSPARENCY, 0, 0, 0)

// GLOBAL: FW190A 0x20cb57fc
ELEMENT_HEADER* oil_temperature_elements = &oil_temperature_background.header;

// GLOBAL: FW190A 0x20cb5800
MOUSE_BEGIN(oil_temperature_mouse, HELPID_FW190A_OIL_TEMP, 0, 0)
MOUSE_END
