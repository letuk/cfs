#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME oil_pressure_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* oil_pressure_elements;
extern MOUSERECT oil_pressure_mouse[];

// Pounds per square inch.
// GLOBAL: P47D 0x20ec5788
NONLINEARITY oil_pressure_scale[] = {
    { { 24, 49 }, 0, 0 },
    { { 24, 24 }, 200, 0 }
};

// Pounds per square inch.
// GLOBAL: P47D 0x20ec57b8
NONLINEARITY fuel_pressure_scale[] = {
    { { 33, 25 }, 25, 0 },
    { { 33, 50 }, 0, 0 }
};

// Degrees Celsius.
// GLOBAL: P47D 0x20ec57e8
NONLINEARITY oil_temperature_scale[] = {
    { { 13, 15 }, -50, 0 },
    { { 20, 9 }, 0, 0 },
    { { 31, 7 }, 50, 0 },
    { { 41, 11 }, 100, 0 },
    { { 46, 18 }, 150, 0 }
};

// GLOBAL: P47D 0x20ec5860
char oil_pressure_name[] = "Oil_Pressure\0";

// GLOBAL: P47D 0x20ec5870
GAUGE_HEADER(58, oil_pressure_name, &oil_pressure_elements, oil_pressure_mouse, 0)

// Original: P47d.gau 0x20ec1770
// FUNCTION: P47D 0x20ec1770
double UpdateOilPressure(MODULE_VAR* variable)
{
    double pressure = variable->var_value.n;

    pressure *= 1 / 144.0;

    if (pressure > 200)
        pressure = 200;
    else if (pressure < 0)
        pressure = 0;
    return pressure;
}

// Original: P47d.gau 0x20ec17b0
// FUNCTION: P47D 0x20ec17b0
double UpdateOilTemperature(MODULE_VAR* variable)
{
    double temperature = variable->var_value.n;

    temperature -= 459.7;
    temperature -= 32;
    temperature *= 0.55556;

    if (temperature > 150)
        temperature = 150;
    else if (temperature < -50)
        temperature = -50;
    return temperature;
}

// Original: P47d.gau 0x20ec1800
// FUNCTION: P47D 0x20ec1800
double UpdateFuelPressure(MODULE_VAR* variable)
{
    double pressure = variable->var_value.n;

    pressure *= 1 / 144.0;

    if (pressure < 0)
        pressure = 0;
    else if (pressure > 25)
        pressure = 25;
    return pressure;
}

// GLOBAL: P47D 0x20ec58e0
ELEMENT_NEEDLE fuel_pressure_needle = {
    ELEMENT_START(ELEMENT_TYPE_NEEDLE, BMP_FUEL_PRESSURE_NEEDLE, 33, 38, 3, 3,
        0, 0, IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0),
    { RECIP_ENGINE1_FUEL_PRESSURE_PSF }, UpdateFuelPressure, 0, 0, 0,
    { 14, 3 }, fuel_pressure_scale, 2, 6
};

// GLOBAL: P47D 0x20ec59c8
ELEMENT_HEADER* fuel_pressure_needles[] = { &fuel_pressure_needle.header, 0 };

// GLOBAL: P47D 0x20ec59d0
ELEMENT_NEEDLE oil_temperature_needle = {
    ELEMENT_START(ELEMENT_TYPE_NEEDLE, BMP_OIL_TEMPERATURE_NEEDLE, 29, 27, -7, 1,
        fuel_pressure_needles, 0, IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0),
    { RECIP_ENGINE1_OIL_TEMP_DEGR }, UpdateOilTemperature, 0, 0, 0,
    { 15, 1 }, oil_temperature_scale, 5, 6
};

// GLOBAL: P47D 0x20ec5ab8
ELEMENT_HEADER* oil_temperature_needles[] = { &oil_temperature_needle.header, 0 };

// GLOBAL: P47D 0x20ec5ac0
ELEMENT_NEEDLE oil_pressure_needle = {
    ELEMENT_START(ELEMENT_TYPE_NEEDLE, BMP_OIL_PRESSURE_NEEDLE, 24, 38, 3, 3,
        oil_temperature_needles, 0, IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0),
    { RECIP_ENGINE1_OIL_PRESS_PSF }, UpdateOilPressure, 0, 0, 0,
    { 14, 3 }, oil_pressure_scale, 2, 6
};

// GLOBAL: P47D 0x20ec5ba8
ELEMENT_HEADER* oil_pressure_needles[] = { &oil_pressure_needle.header, 0 };

// GLOBAL: P47D 0x20ec5bb0
MAKE_STATIC(oil_pressure_background, BMP_OIL_PRESSURE_BACKGROUND, oil_pressure_needles, 0,
    IMAGE_USE_TRANSPARENCY, 0, 0, 0)

// GLOBAL: P47D 0x20ec5c0c
ELEMENT_HEADER* oil_pressure_elements = &oil_pressure_background.header;

// GLOBAL: P47D 0x20ec5c10
MOUSE_BEGIN(oil_pressure_mouse, HELPID_P47_ENGINE, 0, 0)
MOUSE_END
