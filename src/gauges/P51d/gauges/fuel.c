#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME fuel_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* fuel_elements;
extern MOUSERECT fuel_mouse[];
void IgnoreService(GAUGEHDR* gauge, int service_id, unsigned int extra_data);

// US gallons.
// GLOBAL: P51D 0x20fc47d0
NONLINEARITY fuel_scale[] = {
    { { 8, 20 }, 0, 0 },
    { { 12, 17 }, 25, 0 },
    { { 24, 13 }, 50, 0 },
    { { 32, 15 }, 75, 0 },
    { { 36, 17 }, 85, 0 },
    { { 40, 20 }, 92, 0 }
};

// GLOBAL: P51D 0x20fc4860
char fuel_name[] = "Fuel\0";

// GLOBAL: P51D 0x20fc4868
GAUGE_HEADER(49, fuel_name, &fuel_elements, fuel_mouse, IgnoreService)

// GLOBAL: P51D 0x20fc48d8
FAILURE_RECORD fuel_failures[] = {
    { FAIL_SYSTEM_ELECTRICAL, FAIL_ACTION_ZERO },
    { FAIL_GAUGE_FUEL_INDICATORS, FAIL_ACTION_FREEZE },
    { FAIL_NONE, FAIL_ACTION_NONE }
};

// Original: P51d.gau 0x20fc12a0
// FUNCTION: P51D 0x20fc12a0
double UpdateFuel(ELEMENT_NEEDLE* needle)
{
    double gallons = needle->source_var.var_value.n;

    if (gallons > 92)
        gallons = 92;
    else if (gallons < 0)
        gallons = 0;
    return gallons;
}

// Original: P51d.gau 0x20fc12e0
// FUNCTION: P51D 0x20fc12e0
void IgnoreService(GAUGEHDR* gauge, int service_id, unsigned int extra_data)
{
}

// GLOBAL: P51D 0x20fc4900
MAKE_NEEDLE(fuel_needle, BMP_FUEL_NEEDLE, 0, fuel_failures,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 24, 32, -5, 2,
    SELECTED_FUEL_QUANTITY_GALLONS, UpdateFuel, fuel_scale, 6, 6)

// GLOBAL: P51D 0x20fc49e8
ELEMENT_HEADER* fuel_needles[] = { &fuel_needle.header, 0 };

// GLOBAL: P51D 0x20fc49f0
MAKE_STATIC(fuel_background, BMP_FUEL_BACKGROUND, fuel_needles, fuel_failures,
    IMAGE_USE_TRANSPARENCY, 0, 0, 0)

// GLOBAL: P51D 0x20fc4a4c
ELEMENT_HEADER* fuel_elements = &fuel_background.header;

// GLOBAL: P51D 0x20fc4a50
MOUSE_BEGIN(fuel_mouse, HELPID_P51_FUEL, 0, 0)
MOUSE_END
