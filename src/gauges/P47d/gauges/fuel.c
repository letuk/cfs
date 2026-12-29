#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME fuel_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* fuel_elements;
extern MOUSERECT fuel_mouse[];
void IgnoreService(GAUGEHDR* gauge, int service_id, unsigned int extra_data);

// US gallons.
// GLOBAL: P47D 0x20ec45a0
NONLINEARITY fuel_scale[] = {
    { { 40, 47 }, 0, 0 },
    { { 39, 13 }, 185, 0 }
};

// US gallons.
// GLOBAL: P47D 0x20ec45d0
NONLINEARITY fuel_center2_scale[] = {
    { { 22, 11 }, 80, 0 },
    { { 22, 48 }, 0, 0 }
};

// GLOBAL: P47D 0x20ec4600
char fuel_name[] = "Fuel\0";

// GLOBAL: P47D 0x20ec4608
GAUGE_HEADER(61, fuel_name, &fuel_elements, fuel_mouse, IgnoreService)

// GLOBAL: P47D 0x20ec4678
FAILURE_RECORD fuel_failures[] = {
    { FAIL_SYSTEM_ELECTRICAL, FAIL_ACTION_ZERO },
    { FAIL_GAUGE_FUEL_INDICATORS, FAIL_ACTION_FREEZE },
    { FAIL_NONE, FAIL_ACTION_NONE }
};

// Original: P47d.gau 0x20ec12a0
// FUNCTION: P47D 0x20ec12a0
double UpdateFuel(ELEMENT_NEEDLE* needle)
{
    double gallons = needle->source_var.var_value.n;

    if (gallons > 185)
        gallons = 185;
    else if (gallons < 0)
        gallons = 0;
    return gallons;
}

// Original: P47d.gau 0x20ec12e0
// FUNCTION: P47D 0x20ec12e0
double UpdateFuelCenter2(ELEMENT_NEEDLE* needle)
{
    double gallons = needle->source_var.var_value.n;

    if (gallons > 80)
        gallons = 80;
    else if (gallons < 0)
        gallons = 0;
    return gallons;
}

// GLOBAL: P47D 0x20ec46a0
MAKE_NEEDLE(fuel_center2_needle, BMP_FUEL_NEEDLE, 0, fuel_failures,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 7, 30, -5, 2,
    FUEL_QUANTITY_CENTER2, UpdateFuelCenter2, fuel_center2_scale, 2, 6)

// GLOBAL: P47D 0x20ec4788
MAKE_NEEDLE(fuel_needle, BMP_FUEL_NEEDLE, 0, fuel_failures,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 51, 30, -5, 2,
    FUEL_QUANTITY_CENTER, UpdateFuel, fuel_scale, 2, 6)

// GLOBAL: P47D 0x20ec4870
ELEMENT_HEADER* fuel_needles[] = { &fuel_needle.header, &fuel_center2_needle.header, 0 };

// GLOBAL: P47D 0x20ec4880
MAKE_STATIC(fuel_background, BMP_FUEL_BACKGROUND, fuel_needles, fuel_failures,
    IMAGE_USE_TRANSPARENCY, 0, 0, 0)

// GLOBAL: P47D 0x20ec48dc
ELEMENT_HEADER* fuel_elements = &fuel_background.header;

// GLOBAL: P47D 0x20ec48e0
MOUSE_BEGIN(fuel_mouse, HELPID_P47_FUEL, 0, 0)
MOUSE_END
