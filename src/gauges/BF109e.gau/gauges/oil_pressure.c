#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME oil_pressure_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* oil_pressure_elements;
extern MOUSERECT oil_pressure_mouse[];

// Kilograms per square centimeter.
// GLOBAL: BF109E 0x20b05840
NONLINEARITY oil_pressure_scale[] = {
    { { 34, 12 }, 10, 0 },
    { { 34, 48 }, 0, 0 }
};

// Kilograms per square centimeter.
// GLOBAL: BF109E 0x20b05870
NONLINEARITY fuel_pressure_scale[] = {
    { { 21, 46 }, 0, 0 },
    { { 23, 11 }, 10, 0 }
};

// GLOBAL: BF109E 0x20b058a0
char oil_pressure_name[] = "Oil_Pressure\0";

// GLOBAL: BF109E 0x20b058b0
GAUGE_HEADER(57, oil_pressure_name, &oil_pressure_elements, oil_pressure_mouse, 0)

// Original: BF109e.gau 0x20b01760
// FUNCTION: BF109E 0x20b01760
double UpdateOilPressure(MODULE_VAR* variable)
{
    double pressure = variable->var_value.n;

    pressure *= 1 / 144.0;
    pressure *= 0.0703;

    if (pressure > 10)
        pressure = 10;
    else if (pressure < 0)
        pressure = 0;
    return pressure;
}

// Original: BF109e.gau 0x20b017b0
// FUNCTION: BF109E 0x20b017b0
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

// GLOBAL: BF109E 0x20b05920
ELEMENT_NEEDLE fuel_pressure_needle = {
    ELEMENT_START(ELEMENT_TYPE_NEEDLE, BMP_FUEL_PRESSURE_NEEDLE, 29, 29, 9, 3,
        0, 0, IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0),
    { RECIP_ENGINE1_FUEL_PRESSURE_PSF }, UpdateFuelPressure, 0, 0, 0,
    { 14, 3 }, fuel_pressure_scale, 2, 6
};

// GLOBAL: BF109E 0x20b05a08
ELEMENT_HEADER* fuel_pressure_needles[] = { &fuel_pressure_needle.header, 0 };

// GLOBAL: BF109E 0x20b05a10
ELEMENT_NEEDLE oil_pressure_needle = {
    ELEMENT_START(ELEMENT_TYPE_NEEDLE, BMP_OIL_PRESSURE_NEEDLE, 29, 29, 9, 3,
        fuel_pressure_needles, 0, IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0),
    { RECIP_ENGINE1_OIL_PRESS_PSF }, UpdateOilPressure, 0, 0, 0,
    { 14, 3 }, oil_pressure_scale, 2, 6
};

// GLOBAL: BF109E 0x20b05af8
ELEMENT_HEADER* oil_pressure_needles[] = { &oil_pressure_needle.header, 0 };

// GLOBAL: BF109E 0x20b05b00
MAKE_STATIC(oil_pressure_background, BMP_OIL_PRESSURE_BACKGROUND, oil_pressure_needles, 0,
    IMAGE_USE_TRANSPARENCY, 0, 0, 0)

// GLOBAL: BF109E 0x20b05b5c
ELEMENT_HEADER* oil_pressure_elements = &oil_pressure_background.header;

// GLOBAL: BF109E 0x20b05b60
MOUSE_BEGIN(oil_pressure_mouse, HELPID_BF109_FUEL_OIL_PRESSURE, 0, 0)
MOUSE_END
