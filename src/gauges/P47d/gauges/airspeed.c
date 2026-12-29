#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME airspeed_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* airspeed_elements;
extern MOUSERECT airspeed_mouse[];

// Miles per hour.
// GLOBAL: P47D 0x20ec3000
NONLINEARITY airspeed_scale[] = {
    { { 36, 7 }, 0, 0 },
    { { 41, 8 }, 50, 0 },
    { { 55, 15 }, 100, 0 },
    { { 66, 35 }, 150, 0 },
    { { 56, 57 }, 200, 0 },
    { { 33, 66 }, 250, 0 },
    { { 15, 53 }, 300, 0 },
    { { 9, 41 }, 400, 0 },
    { { 8, 27 }, 500, 0 },
    { { 17, 17 }, 600, 0 },
    { { 28, 10 }, 700, 0 }
};

// GLOBAL: P47D 0x20ec3108
char airspeed_name[] = "Airspeed\0";

// GLOBAL: P47D 0x20ec3118
GAUGE_HEADER(74, airspeed_name, &airspeed_elements, airspeed_mouse, 0)

// GLOBAL: P47D 0x20ec3188
FAILURE_RECORD airspeed_failures[] = {
    { FAIL_GAUGE_AIRSPEED, FAIL_ACTION_FREEZE },
    { FAIL_SYSTEM_PITOT_STATIC, FAIL_ACTION_FREEZE },
    { FAIL_NONE, FAIL_ACTION_NONE }
};

// Original: P47d.gau 0x20ec1020
// FUNCTION: P47D 0x20ec1020
double UpdateAirspeed(ELEMENT_NEEDLE* needle)
{
    double speed = needle->source_var.var_value.n;

    speed *= 1.15;

    if (speed > 700)
        speed = 700;
    else if (speed < 0)
        speed = 0;
    return speed;
}

// GLOBAL: P47D 0x20ec31b0
MAKE_NEEDLE(airspeed_needle, BMP_AIRSPEED_NEEDLE, 0, airspeed_failures,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 37, 37, 11, 3,
    AIRSPEED, UpdateAirspeed, airspeed_scale, 11, 12)

// GLOBAL: P47D 0x20ec3298
ELEMENT_HEADER* airspeed_needles[] = { &airspeed_needle.header, 0 };

// GLOBAL: P47D 0x20ec32a0
MAKE_STATIC(airspeed_background, BMP_AIRSPEED_BACKGROUND, airspeed_needles, airspeed_failures,
    IMAGE_USE_TRANSPARENCY, 0, 0, 0)

// GLOBAL: P47D 0x20ec32fc
ELEMENT_HEADER* airspeed_elements = &airspeed_background.header;

// GLOBAL: P47D 0x20ec3300
MOUSE_BEGIN(airspeed_mouse, HELPID_P47_AIRSPEED, 0, 0)
MOUSE_END
