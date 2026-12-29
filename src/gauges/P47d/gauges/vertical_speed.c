#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME vertical_speed_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* vertical_speed_elements;
extern MOUSERECT vertical_speed_mouse[];

// Feet per minute.
// GLOBAL: P47D 0x20ec65b8
NONLINEARITY vertical_speed_scale[] = {
    { { 63, 40 }, -6000, 0 },
    { { 54, 57 }, -4000, 0 },
    { { 31, 63 }, -2000, 0 },
    { { 17, 54 }, -1000, 0 },
    { { 10, 46 }, -500, 0 },
    { { 8, 34 }, 0, 0 },
    { { 12, 24 }, 500, 0 },
    { { 16, 15 }, 1000, 0 },
    { { 31, 8 }, 2000, 0 },
    { { 53, 13 }, 4000, 0 },
    { { 63, 30 }, 6000, 0 }
};

// GLOBAL: P47D 0x20ec66c0
char vertical_speed_name[] = "Vertical_Speed\0";

// GLOBAL: P47D 0x20ec66d0
GAUGE_HEADER(70, vertical_speed_name, &vertical_speed_elements, vertical_speed_mouse, 0)

// GLOBAL: P47D 0x20ec6740
FAILURE_RECORD vertical_speed_failures[] = {
    { FAIL_GAUGE_VERTICAL_SPEED, FAIL_ACTION_FREEZE },
    { FAIL_SYSTEM_PITOT_STATIC, FAIL_ACTION_ZERO },
    { FAIL_NONE, FAIL_ACTION_NONE }
};

// Original: P47d.gau 0x20ec1920
// FUNCTION: P47D 0x20ec1920
double UpdateVerticalSpeed(double speed)
{
    // Convert units of 1/256 meter per second to feet per minute.
    speed *= 60 * 3.28084 / 256;

    if (speed > 6000)
        speed = 6000;
    if (speed < -6000)
        speed = -6000;
    return speed;
}

// GLOBAL: P47D 0x20ec6768
ELEMENT_NEEDLE vertical_speed_needle = {
    ELEMENT_START(ELEMENT_TYPE_NEEDLE, BMP_VERTICAL_SPEED_NEEDLE, 35, 35, 13, 3,
        0, vertical_speed_failures, IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0),
    { VERTICAL_SPEED }, 0, UpdateVerticalSpeed, 0, 0,
    { 35, 3 }, vertical_speed_scale, 11, 6
};

// GLOBAL: P47D 0x20ec6850
ELEMENT_HEADER* vertical_speed_needles[] = { &vertical_speed_needle.header, 0 };

// GLOBAL: P47D 0x20ec6858
MAKE_STATIC(vertical_speed_background, BMP_VERTICAL_SPEED_BACKGROUND, vertical_speed_needles, vertical_speed_failures,
    IMAGE_USE_TRANSPARENCY, 0, 0, 0)

// GLOBAL: P47D 0x20ec68b4
ELEMENT_HEADER* vertical_speed_elements = &vertical_speed_background.header;

// GLOBAL: P47D 0x20ec68b8
MOUSE_BEGIN(vertical_speed_mouse, HELPID_P47_VERTICAL_SPEED, 0, 0)
MOUSE_END
