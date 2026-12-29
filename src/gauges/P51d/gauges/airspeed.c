#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME airspeed_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* airspeed_elements;
extern MOUSERECT airspeed_mouse[];

// Miles per hour.
// GLOBAL: P51D 0x20fc3000
NONLINEARITY airspeed_scale[] = {
    { { 31, 8 }, 0, 0 },
    { { 38, 9 }, 50, 0 },
    { { 56, 19 }, 100, 0 },
    { { 58, 42 }, 150, 0 },
    { { 39, 58 }, 200, 0 },
    { { 16, 54 }, 250, 0 },
    { { 10, 43 }, 300, 0 },
    { { 7, 31 }, 400, 0 },
    { { 11, 18 }, 500, 0 },
    { { 23, 10 }, 600, 0 }
};

// The names end with a second zero byte in retail.
// GLOBAL: P51D 0x20fc30f0
char airspeed_name[] = "Airspeed\0";

// GLOBAL: P51D 0x20fc3100
GAUGE_HEADER(67, airspeed_name, &airspeed_elements, airspeed_mouse, 0)

// GLOBAL: P51D 0x20fc3170
FAILURE_RECORD airspeed_failures[] = {
    { FAIL_GAUGE_AIRSPEED, FAIL_ACTION_FREEZE },
    { FAIL_SYSTEM_PITOT_STATIC, FAIL_ACTION_FREEZE },
    { FAIL_NONE, FAIL_ACTION_NONE }
};

// Original: P51d.gau 0x20fc1020
// FUNCTION: P51D 0x20fc1020
double UpdateAirspeed(ELEMENT_NEEDLE* needle)
{
    double speed = needle->source_var.var_value.n * 1.15;

    if (speed > 600)
        speed = 600;
    else if (speed < 0)
        speed = 0;
    return speed;
}

// GLOBAL: P51D 0x20fc3198
MAKE_NEEDLE(airspeed_needle, BMP_AIRSPEED_NEEDLE, 0, airspeed_failures,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 33, 33, 12, 3,
    AIRSPEED, UpdateAirspeed, airspeed_scale, 10, 12)

// GLOBAL: P51D 0x20fc3280
ELEMENT_HEADER* airspeed_needles[] = { &airspeed_needle.header, 0 };

// GLOBAL: P51D 0x20fc3288
MAKE_STATIC(airspeed_background, BMP_AIRSPEED_BACKGROUND, airspeed_needles, airspeed_failures,
    IMAGE_USE_TRANSPARENCY, 0, 0, 0)

// GLOBAL: P51D 0x20fc32e4
ELEMENT_HEADER* airspeed_elements = &airspeed_background.header;

// GLOBAL: P51D 0x20fc32e8
MOUSE_BEGIN(airspeed_mouse, HELPID_P51_AIRSPEED, 0, 0)
MOUSE_END
