#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME airspeed_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* airspeed_elements;
extern MOUSERECT airspeed_mouse[];

// Kilometers per hour.
// GLOBAL: FW190A 0x20cb3000
NONLINEARITY airspeed_scale[] = {
    { { 36, 64 }, 0, 0 },
    { { 30, 64 }, 100, 0 },
    { { 12, 49 }, 200, 0 },
    { { 12, 25 }, 300, 0 },
    { { 28, 10 }, 400, 0 },
    { { 52, 12 }, 500, 0 },
    { { 63, 32 }, 600, 0 },
    { { 56, 54 }, 700, 0 },
    { { 32, 53 }, 800, 0 },
    { { 22, 43 }, 900, 0 }
};

// The names end with a second zero byte in retail.
// GLOBAL: FW190A 0x20cb30f0
char airspeed_name[] = "Airspeed\0";

// GLOBAL: FW190A 0x20cb3100
GAUGE_HEADER(73, airspeed_name, &airspeed_elements, airspeed_mouse, 0)

// GLOBAL: FW190A 0x20cb3170
FAILURE_RECORD airspeed_failures[] = {
    { FAIL_GAUGE_AIRSPEED, FAIL_ACTION_FREEZE },
    { FAIL_SYSTEM_PITOT_STATIC, FAIL_ACTION_FREEZE },
    { FAIL_NONE, FAIL_ACTION_NONE }
};

// Original: FW190a.gau 0x20cb1020
// FUNCTION: FW190A 0x20cb1020
double UpdateAirspeed(ELEMENT_NEEDLE* needle)
{
    double speed = needle->source_var.var_value.n;

    speed *= 1.15;
    speed *= 1.6094;

    if (speed > 900)
        speed = 900;
    else if (speed < 0)
        speed = 0;
    return speed;
}

// GLOBAL: FW190A 0x20cb3198
MAKE_NEEDLE(airspeed_needle, BMP_AIRSPEED_NEEDLE, 0, airspeed_failures,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 36, 36, 13, 6,
    AIRSPEED, UpdateAirspeed, airspeed_scale, 10, 12)

// GLOBAL: FW190A 0x20cb3280
ELEMENT_HEADER* airspeed_needles[] = { &airspeed_needle.header, 0 };

// GLOBAL: FW190A 0x20cb3288
MAKE_STATIC(airspeed_background, BMP_AIRSPEED_BACKGROUND, airspeed_needles, airspeed_failures,
    IMAGE_USE_TRANSPARENCY, 0, 0, 0)

// GLOBAL: FW190A 0x20cb32e4
ELEMENT_HEADER* airspeed_elements = &airspeed_background.header;

// GLOBAL: FW190A 0x20cb32e8
MOUSE_BEGIN(airspeed_mouse, HELPID_FW190A_AIRSPEED, 0, 0)
MOUSE_END
