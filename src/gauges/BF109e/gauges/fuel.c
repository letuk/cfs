#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME fuel_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* fuel_elements;
extern MOUSERECT fuel_mouse[];
void IgnoreService(GAUGEHDR* gauge, int service_id, unsigned int extra_data);

// Liters.
// GLOBAL: BF109E 0x20b047b0
NONLINEARITY fuel_scale[] = {
    { { 13, 18 }, 0, 0 },
    { { 20, 15 }, 100, 0 },
    { { 28, 14 }, 200, 0 },
    { { 37, 15 }, 300, 0 },
    { { 44, 18 }, 400, 0 }
};

// GLOBAL: BF109E 0x20b04828
char fuel_name[] = "Fuel\0";

// GLOBAL: BF109E 0x20b04830
GAUGE_HEADER(57, fuel_name, &fuel_elements, fuel_mouse, IgnoreService)

// GLOBAL: BF109E 0x20b048a0
FAILURE_RECORD fuel_failures[] = {
    { FAIL_SYSTEM_ELECTRICAL, FAIL_ACTION_ZERO },
    { FAIL_GAUGE_FUEL_INDICATORS, FAIL_ACTION_FREEZE },
    { FAIL_NONE, FAIL_ACTION_NONE }
};

// Original: BF109e.gau 0x20b01300
// FUNCTION: BF109E 0x20b01300
double UpdateFuel(ELEMENT_NEEDLE* needle)
{
    // US gallons to liters.
    double liters = needle->source_var.var_value.n * 3.785;

    if (liters > 400)
        liters = 400;
    else if (liters < 0)
        liters = 0;
    return liters;
}

// Original: BF109e.gau 0x20b01340
// FUNCTION: BF109E 0x20b01340
void IgnoreService(GAUGEHDR* gauge, int service_id, unsigned int extra_data)
{
}

// GLOBAL: BF109E 0x20b048c8
MAKE_NEEDLE(fuel_needle, BMP_FUEL_NEEDLE, 0, fuel_failures,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 28, 45, -11, 3,
    SELECTED_FUEL_QUANTITY_GALLONS, UpdateFuel, fuel_scale, 5, 6)

// GLOBAL: BF109E 0x20b049b0
ELEMENT_HEADER* fuel_needles[] = { &fuel_needle.header, 0 };

// GLOBAL: BF109E 0x20b049b8
MAKE_STATIC(fuel_background, BMP_FUEL_BACKGROUND, fuel_needles, fuel_failures,
    IMAGE_USE_TRANSPARENCY, 0, 0, 0)

// GLOBAL: BF109E 0x20b04a14
ELEMENT_HEADER* fuel_elements = &fuel_background.header;

// GLOBAL: BF109E 0x20b04a18
MOUSE_BEGIN(fuel_mouse, HELPID_BF109_FUEL, 0, 0)
MOUSE_END
