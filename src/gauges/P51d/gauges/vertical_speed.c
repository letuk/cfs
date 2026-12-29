#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME vertical_speed_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* vertical_speed_elements;
extern MOUSERECT vertical_speed_mouse[];

// Feet per minute.
// GLOBAL: P51D 0x20fc6298
NONLINEARITY vertical_speed_scale[] = {
    { { 58, 38 }, -6000, 0 },
    { { 49, 52 }, -4000, 0 },
    { { 29, 57 }, -2000, 0 },
    { { 17, 50 }, -1000, 0 },
    { { 11, 44 }, -500, 0 },
    { { 8, 34 }, 0, 0 },
    { { 11, 23 }, 500, 0 },
    { { 16, 16 }, 1000, 0 },
    { { 29, 8 }, 2000, 0 },
    { { 50, 14 }, 4000, 0 },
    { { 58, 29 }, 6000, 0 }
};

// GLOBAL: P51D 0x20fc63a0
char vertical_speed_name[] = "Vertical_Speed\0";

// GLOBAL: P51D 0x20fc63b0
GAUGE_HEADER(67, vertical_speed_name, &vertical_speed_elements, vertical_speed_mouse, 0)

// GLOBAL: P51D 0x20fc6420
FAILURE_RECORD vertical_speed_failures[] = {
    { FAIL_GAUGE_VERTICAL_SPEED, FAIL_ACTION_FREEZE },
    { FAIL_SYSTEM_PITOT_STATIC, FAIL_ACTION_ZERO },
    { FAIL_NONE, FAIL_ACTION_NONE }
};

// Original: P51d.gau 0x20fc18e0
// FUNCTION: P51D 0x20fc18e0
double UpdateVerticalSpeed(double speed)
{
    // Units of 1/256 meter per second to feet per minute.
    speed *= 60.0 * 3.28084 / 256.0;

    if (speed > 6000)
        speed = 6000;
    if (speed < -6000)
        speed = -6000;
    return speed;
}

// GLOBAL: P51D 0x20fc6448
ELEMENT_NEEDLE vertical_speed_needle = {
    ELEMENT_START(ELEMENT_TYPE_NEEDLE, BMP_VERTICAL_SPEED_NEEDLE, 33, 33, 10, 3,
        0, vertical_speed_failures, IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0),
    { VERTICAL_SPEED }, 0, UpdateVerticalSpeed, 0, 0,
    { 35, 3 }, vertical_speed_scale, 11, 6
};

// GLOBAL: P51D 0x20fc6530
ELEMENT_HEADER* vertical_speed_needles[] = { &vertical_speed_needle.header, 0 };

// GLOBAL: P51D 0x20fc6538
MAKE_STATIC(vertical_speed_background, BMP_VERTICAL_SPEED_BACKGROUND, vertical_speed_needles, vertical_speed_failures,
    IMAGE_USE_TRANSPARENCY, 0, 0, 0)

// GLOBAL: P51D 0x20fc6594
ELEMENT_HEADER* vertical_speed_elements = &vertical_speed_background.header;

// GLOBAL: P51D 0x20fc6598
MOUSE_BEGIN(vertical_speed_mouse, HELPID_P51_VERTICAL_SPEED, 0, 0)
MOUSE_END
