#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME fuel_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* fuel_elements;
extern MOUSERECT fuel_mouse[];
void IgnoreService(GAUGEHDR* gauge, int service_id, unsigned int extra_data);

// Liters.
// GLOBAL: FW190A 0x20cb4520
NONLINEARITY fuel_scale[] = {
    { { 9, 25 }, 0, 0 },
    { { 20, 17 }, 100, 0 },
    { { 30, 16 }, 200, 0 },
    { { 46, 23 }, 300, 0 }
};

// GLOBAL: FW190A 0x20cb4580
char fuel_name[] = "Fuel\0";

// GLOBAL: FW190A 0x20cb4588
GAUGE_HEADER(56, fuel_name, &fuel_elements, fuel_mouse, IgnoreService)

// GLOBAL: FW190A 0x20cb45f8
FAILURE_RECORD fuel_failures[] = {
    { FAIL_SYSTEM_ELECTRICAL, FAIL_ACTION_ZERO },
    { FAIL_GAUGE_FUEL_INDICATORS, FAIL_ACTION_FREEZE },
    { FAIL_NONE, FAIL_ACTION_NONE }
};

// Original: FW190a.gau 0x20cb12b0
// FUNCTION: FW190A 0x20cb12b0
double UpdateFuel(ELEMENT_NEEDLE* needle)
{
    // US gallons to liters.
    double liters = needle->source_var.var_value.n * 3.785;

    if (liters > 300)
        liters = 300;
    else if (liters < 0)
        liters = 0;
    return liters;
}

// Original: FW190a.gau 0x20cb12f0
// FUNCTION: FW190A 0x20cb12f0
void IgnoreService(GAUGEHDR* gauge, int service_id, unsigned int extra_data)
{
}

// GLOBAL: FW190A 0x20cb4620
MAKE_NEEDLE(fuel_needle, BMP_FUEL_NEEDLE, 0, fuel_failures,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 27, 41, -10, 2,
    SELECTED_FUEL_QUANTITY_GALLONS, UpdateFuel, fuel_scale, 4, 6)

// GLOBAL: FW190A 0x20cb4708
ELEMENT_HEADER* fuel_needles[] = { &fuel_needle.header, 0 };

// GLOBAL: FW190A 0x20cb4710
MAKE_STATIC(fuel_background, BMP_FUEL_BACKGROUND, fuel_needles, fuel_failures,
    IMAGE_USE_TRANSPARENCY, 0, 0, 0)

// GLOBAL: FW190A 0x20cb476c
ELEMENT_HEADER* fuel_elements = &fuel_background.header;

// GLOBAL: FW190A 0x20cb4770
MOUSE_BEGIN(fuel_mouse, HELPID_FW190A_FUEL, 0, 0)
MOUSE_END
