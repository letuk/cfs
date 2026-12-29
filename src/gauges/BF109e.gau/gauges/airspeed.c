#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME airspeed_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* airspeed_elements;
extern MOUSERECT airspeed_mouse[];

// Kilometers per hour.
// GLOBAL: BF109E 0x20b03000
NONLINEARITY airspeed_scale[] = {
    { { 35, 61 }, 0, 0 },
    { { 28, 59 }, 80, 0 },
    { { 14, 47 }, 200, 0 },
    { { 12, 25 }, 300, 0 },
    { { 27, 12 }, 400, 0 },
    { { 49, 13 }, 500, 0 },
    { { 61, 33 }, 600, 0 },
    { { 53, 53 }, 700, 0 },
    { { 43, 59 }, 750, 0 }
};

// The names end with a second zero byte in retail.
// GLOBAL: BF109E 0x20b030d8
char airspeed_name[] = "Airspeed\0";

// GLOBAL: BF109E 0x20b030e8
GAUGE_HEADER(71, airspeed_name, &airspeed_elements, airspeed_mouse, 0)

// GLOBAL: BF109E 0x20b03158
FAILURE_RECORD airspeed_failures[] = {
    { FAIL_GAUGE_AIRSPEED, FAIL_ACTION_FREEZE },
    { FAIL_SYSTEM_PITOT_STATIC, FAIL_ACTION_FREEZE },
    { FAIL_NONE, FAIL_ACTION_NONE }
};

// Original: BF109e.gau 0x20b01020
// FUNCTION: BF109E 0x20b01020
double UpdateAirspeed(ELEMENT_NEEDLE* needle)
{
    double speed = needle->source_var.var_value.n;

    speed *= 1.15;
    speed *= 1.6094;

    if (speed > 750)
        speed = 750;
    else if (speed < 0)
        speed = 0;
    return speed;
}

// GLOBAL: BF109E 0x20b03180
MAKE_NEEDLE(airspeed_needle, BMP_AIRSPEED_NEEDLE, 0, airspeed_failures,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 35, 36, 12, 5,
    AIRSPEED, UpdateAirspeed, airspeed_scale, 9, 12)

// GLOBAL: BF109E 0x20b03268
ELEMENT_HEADER* airspeed_needles[] = { &airspeed_needle.header, 0 };

// GLOBAL: BF109E 0x20b03270
MAKE_STATIC(airspeed_background, BMP_AIRSPEED_BACKGROUND, airspeed_needles, airspeed_failures,
    IMAGE_USE_TRANSPARENCY, 0, 0, 0)

// GLOBAL: BF109E 0x20b032cc
ELEMENT_HEADER* airspeed_elements = &airspeed_background.header;

// GLOBAL: BF109E 0x20b032d0
MOUSE_BEGIN(airspeed_mouse, HELPID_BF109_AIRSPEED, 0, 0)
MOUSE_END
