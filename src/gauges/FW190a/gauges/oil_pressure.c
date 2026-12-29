#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME oil_pressure_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* oil_pressure_elements;
extern MOUSERECT oil_pressure_mouse[];

// Oil and fuel use the same conversion, but the oil scale runs to 100.
// GLOBAL: FW190A 0x20cb5210
NONLINEARITY oil_pressure_scale[] = {
    { { 34, 12 }, 100, 0 },
    { { 34, 48 }, 0, 0 }
};

// Kilograms per square centimeter.
// GLOBAL: FW190A 0x20cb5240
NONLINEARITY fuel_pressure_scale[] = {
    { { 21, 46 }, 0, 0 },
    { { 23, 11 }, 10, 0 }
};

// GLOBAL: FW190A 0x20cb5270
char oil_pressure_name[] = "Oil_Pressure\0";

// GLOBAL: FW190A 0x20cb5280
GAUGE_HEADER(56, oil_pressure_name, &oil_pressure_elements, oil_pressure_mouse, 0)

// Original: FW190a.gau 0x20cb14b0
// FUNCTION: FW190A 0x20cb14b0
double UpdateOilPressure(MODULE_VAR* variable)
{
    // Pounds per square foot to kilograms per square centimeter.
    double pressure = variable->var_value.n;

    pressure *= 1 / 144.0;
    pressure *= 0.0703;

    if (pressure > 100)
        pressure = 100;
    else if (pressure < 0)
        pressure = 0;
    return pressure;
}

// Original: FW190a.gau 0x20cb1500
// FUNCTION: FW190A 0x20cb1500
double UpdateFuelPressure(MODULE_VAR* variable)
{
    double pressure = variable->var_value.n;

    pressure *= 1 / 144.0;
    pressure *= 0.0703;

    if (pressure < 0)
        pressure = 0;
    else if (pressure > 10)
        pressure = 10;
    return pressure;
}

// GLOBAL: FW190A 0x20cb52f0
ELEMENT_NEEDLE fuel_pressure_needle = {
    ELEMENT_START(ELEMENT_TYPE_NEEDLE, BMP_FUEL_PRESSURE_NEEDLE, 29, 29, 9, 3,
        0, 0, IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0),
    { RECIP_ENGINE1_FUEL_PRESSURE_PSF }, UpdateFuelPressure, 0, 0, 0,
    { 14, 3 }, fuel_pressure_scale, 2, 6
};

// GLOBAL: FW190A 0x20cb53d8
ELEMENT_HEADER* fuel_pressure_needles[] = { &fuel_pressure_needle.header, 0 };

// GLOBAL: FW190A 0x20cb53e0
ELEMENT_NEEDLE oil_pressure_needle = {
    ELEMENT_START(ELEMENT_TYPE_NEEDLE, BMP_OIL_PRESSURE_NEEDLE, 28, 28, 9, 3,
        fuel_pressure_needles, 0, IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0),
    { RECIP_ENGINE1_OIL_PRESS_PSF }, UpdateOilPressure, 0, 0, 0,
    { 14, 3 }, oil_pressure_scale, 2, 6
};

// GLOBAL: FW190A 0x20cb54c8
ELEMENT_HEADER* oil_pressure_needles[] = { &oil_pressure_needle.header, 0 };

// GLOBAL: FW190A 0x20cb54d0
MAKE_STATIC(oil_pressure_background, BMP_OIL_PRESSURE_BACKGROUND, oil_pressure_needles, 0,
    IMAGE_USE_TRANSPARENCY, 0, 0, 0)

// GLOBAL: FW190A 0x20cb552c
ELEMENT_HEADER* oil_pressure_elements = &oil_pressure_background.header;

// GLOBAL: FW190A 0x20cb5530
MOUSE_BEGIN(oil_pressure_mouse, HELPID_FW190A_OIL_PRESSURE, 0, 0)
MOUSE_END
