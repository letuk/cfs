#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME oil_pressure_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* oil_pressure_elements;
extern MOUSERECT oil_pressure_mouse[];

// Pounds per square inch.
// GLOBAL: P51D 0x20fc5468
NONLINEARITY oil_pressure_scale[] = {
    { { 22, 47 }, 0, 0 },
    { { 22, 24 }, 200, 0 }
};

// Pounds per square inch.
// GLOBAL: P51D 0x20fc5498
NONLINEARITY fuel_pressure_scale[] = {
    { { 30, 24 }, 25, 0 },
    { { 30, 47 }, 0, 0 }
};

// Degrees Celsius.
// GLOBAL: P51D 0x20fc54c8
NONLINEARITY oil_temperature_scale[] = {
    { { 11, 15 }, -50, 0 },
    { { 18, 9 }, 0, 0 },
    { { 28, 7 }, 50, 0 },
    { { 38, 10 }, 100, 0 },
    { { 43, 16 }, 150, 0 }
};

// GLOBAL: P51D 0x20fc5540
char oil_pressure_name[] = "Oil_Pressure\0";

// GLOBAL: P51D 0x20fc5550
GAUGE_HEADER(54, oil_pressure_name, &oil_pressure_elements, oil_pressure_mouse, 0)

// Original: P51d.gau 0x20fc1730
// FUNCTION: P51D 0x20fc1730
double UpdateOilPressure(MODULE_VAR* variable)
{
    double pressure = variable->var_value.n * (1 / 144.0);

    if (pressure > 200)
        pressure = 200;
    else if (pressure < 0)
        pressure = 0;
    return pressure;
}

// Original: P51d.gau 0x20fc1770
// FUNCTION: P51D 0x20fc1770
double UpdateOilTemperature(MODULE_VAR* variable)
{
    // Rankine to Celsius.
    double temperature = (variable->var_value.n - 459.7 - 32.0) * 0.55556;

    if (temperature > 150)
        temperature = 150;
    else if (temperature < -50)
        temperature = -50;
    return temperature;
}

// Original: P51d.gau 0x20fc17c0
// FUNCTION: P51D 0x20fc17c0
double UpdateFuelPressure(MODULE_VAR* variable)
{
    double pressure = variable->var_value.n * (1 / 144.0);

    if (pressure < 0)
        pressure = 0;
    else if (pressure > 25)
        pressure = 25;
    return pressure;
}

// GLOBAL: P51D 0x20fc55c0
ELEMENT_NEEDLE fuel_pressure_needle = {
    ELEMENT_START(ELEMENT_TYPE_NEEDLE, BMP_FUEL_PRESSURE_NEEDLE, 31, 35, 3, 3,
        0, 0, IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0),
    { RECIP_ENGINE1_FUEL_PRESSURE_PSF }, UpdateFuelPressure, 0, 0, 0,
    { 14, 3 }, fuel_pressure_scale, 2, 6
};

// GLOBAL: P51D 0x20fc56a8
ELEMENT_HEADER* fuel_pressure_needles[] = { &fuel_pressure_needle.header, 0 };

// GLOBAL: P51D 0x20fc56b0
ELEMENT_NEEDLE oil_temperature_needle = {
    ELEMENT_START(ELEMENT_TYPE_NEEDLE, BMP_OIL_TEMPERATURE_NEEDLE, 26, 25, -7, 1,
        fuel_pressure_needles, 0, IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0),
    { RECIP_ENGINE1_OIL_TEMP_DEGR }, UpdateOilTemperature, 0, 0, 0,
    { 15, 1 }, oil_temperature_scale, 5, 6
};

// GLOBAL: P51D 0x20fc5798
ELEMENT_HEADER* oil_temperature_needles[] = { &oil_temperature_needle.header, 0 };

// GLOBAL: P51D 0x20fc57a0
ELEMENT_NEEDLE oil_pressure_needle = {
    ELEMENT_START(ELEMENT_TYPE_NEEDLE, BMP_OIL_PRESSURE_NEEDLE, 22, 35, 3, 3,
        oil_temperature_needles, 0, IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0),
    { RECIP_ENGINE1_OIL_PRESS_PSF }, UpdateOilPressure, 0, 0, 0,
    { 14, 3 }, oil_pressure_scale, 2, 6
};

// GLOBAL: P51D 0x20fc5888
ELEMENT_HEADER* oil_pressure_needles[] = { &oil_pressure_needle.header, 0 };

// GLOBAL: P51D 0x20fc5890
MAKE_STATIC(oil_pressure_background, BMP_OIL_PRESSURE_BACKGROUND, oil_pressure_needles, 0,
    IMAGE_USE_TRANSPARENCY, 0, 0, 0)

// GLOBAL: P51D 0x20fc58ec
ELEMENT_HEADER* oil_pressure_elements = &oil_pressure_background.header;

// GLOBAL: P51D 0x20fc58f0
MOUSE_BEGIN(oil_pressure_mouse, HELPID_P51_ENGINE, 0, 0)
MOUSE_END
