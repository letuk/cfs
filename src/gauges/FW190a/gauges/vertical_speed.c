#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME vertical_speed_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* vertical_speed_elements;
extern MOUSERECT vertical_speed_mouse[];

// Meters per second.
// GLOBAL: FW190A 0x20cb5dd8
NONLINEARITY vertical_speed_scale[] = {
    { { 54, 54 }, -30, 0 },
    { { 45, 62 }, -20, 0 },
    { { 33, 62 }, -10, 0 },
    { { 18, 57 }, -5, 0 },
    { { 11, 36 }, 0, 0 },
    { { 19, 17 }, 5, 0 },
    { { 32, 10 }, 10, 0 },
    { { 45, 11 }, 20, 0 },
    { { 54, 18 }, 30, 0 }
};

// GLOBAL: FW190A 0x20cb5eb0
char vertical_speed_name[] = "Vertical_Speed\0";

// GLOBAL: FW190A 0x20cb5ec0
GAUGE_HEADER(73, vertical_speed_name, &vertical_speed_elements, vertical_speed_mouse, 0)

// GLOBAL: FW190A 0x20cb5f30
FAILURE_RECORD vertical_speed_failures[] = {
    { FAIL_GAUGE_VERTICAL_SPEED, FAIL_ACTION_FREEZE },
    { FAIL_SYSTEM_PITOT_STATIC, FAIL_ACTION_ZERO },
    { FAIL_NONE, FAIL_ACTION_NONE }
};

// Original: FW190a.gau 0x20cb1610
// FUNCTION: FW190A 0x20cb1610
double UpdateVerticalSpeed(double speed)
{
    // The simulator reports 256 units per meter per second.
    speed *= 1 / 256.0;

    if (speed > 30)
        speed = 30;
    if (speed < -30)
        speed = -30;
    return speed;
}

// GLOBAL: FW190A 0x20cb5f58
ELEMENT_NEEDLE vertical_speed_needle = {
    ELEMENT_START(ELEMENT_TYPE_NEEDLE, BMP_VERTICAL_SPEED_NEEDLE, 36, 36, 4, 4,
        0, vertical_speed_failures, IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0),
    { VERTICAL_SPEED }, 0, UpdateVerticalSpeed, 0, 0,
    { 35, 4 }, vertical_speed_scale, 9, 6
};

// GLOBAL: FW190A 0x20cb6040
ELEMENT_HEADER* vertical_speed_needles[] = { &vertical_speed_needle.header, 0 };

// GLOBAL: FW190A 0x20cb6048
MAKE_STATIC(vertical_speed_background, BMP_VERTICAL_SPEED_BACKGROUND, vertical_speed_needles, vertical_speed_failures,
    IMAGE_USE_TRANSPARENCY, 0, 0, 0)

// GLOBAL: FW190A 0x20cb60a4
ELEMENT_HEADER* vertical_speed_elements = &vertical_speed_background.header;

// GLOBAL: FW190A 0x20cb60a8
MOUSE_BEGIN(vertical_speed_mouse, HELPID_FW190A_VERTICAL_SPEED, 0, 0)
MOUSE_END
