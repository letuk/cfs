#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME turn_indicator_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* turn_indicator_elements;
extern MOUSERECT turn_indicator_mouse[];

// Heading rate.
// GLOBAL: P47D 0x20ec6158
NONLINEARITY turn_indicator_scale[] = {
    { { 18, 18 }, -1092, 0 },
    { { 29, 14 }, -546, 0 },
    { { 36, 14 }, 0, 0 },
    { { 44, 16 }, 546, 0 },
    { { 52, 19 }, 1092, 0 }
};

// GLOBAL: P47D 0x20ec61d0
char turn_indicator_name[] = "Turn_Indicator\0";

// GLOBAL: P47D 0x20ec61e0
GAUGE_HEADER(74, turn_indicator_name, &turn_indicator_elements, turn_indicator_mouse, 0)

// GLOBAL: P47D 0x20ec6250
FAILURE_RECORD turn_indicator_failures[] = {
    { FAIL_GAUGE_TURN_COORDINATOR, FAIL_ACTION_FREEZE },
    { FAIL_SYSTEM_ELECTRICAL, FAIL_ACTION_ZERO },
    { FAIL_NONE, FAIL_ACTION_NONE }
};

// Original: P47d.gau 0x20ec18b0
// FUNCTION: P47D 0x20ec18b0
double UpdateTurnBall(MODULE_VAR* variable)
{
    // The vertical offset uses the magnitude of the lateral displacement.
    if (variable->var_value.n < 0)
        variable->var_value.n *= -1;
    return variable->var_value.n;
}

// Original: P47d.gau 0x20ec18e0
// FUNCTION: P47D 0x20ec18e0
double UpdateTurnNeedle(MODULE_VAR* variable)
{
    if (variable->var_value.n > 1092)
        return 1092;
    if (variable->var_value.n < -1092)
        return -1092;
    return variable->var_value.n;
}

// GLOBAL: P47D 0x20ec6278
ELEMENT_SLIDER turn_indicator_ball = {
    ELEMENT_START(ELEMENT_TYPE_SLIDER, BMP_TURN_INDICATOR_BALL, 33, 41, 0, 0,
        0, 0, IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0),
    { TURN_COORDINATOR_BALL_POS }, 0, 21 / 128.0, 0,
    { TURN_COORDINATOR_BALL_POS }, UpdateTurnBall, -1 / 32.0
};

// GLOBAL: P47D 0x20ec6328
ELEMENT_HEADER* turn_indicator_balls[] = { &turn_indicator_ball.header, 0 };

// GLOBAL: P47D 0x20ec6330
ELEMENT_NEEDLE turn_indicator_needle = {
    ELEMENT_START(ELEMENT_TYPE_NEEDLE, BMP_TURN_INDICATOR_NEEDLE, 36, 37, 3, 3,
        turn_indicator_balls, turn_indicator_failures, IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0),
    { DELTA_HEADING_RATE }, UpdateTurnNeedle, 0, 0, 0,
    { 55, 3 }, turn_indicator_scale, 5, 1
};

// GLOBAL: P47D 0x20ec6418
ELEMENT_HEADER* turn_indicator_needles[] = { &turn_indicator_needle.header, 0 };

// GLOBAL: P47D 0x20ec6420
MAKE_STATIC(turn_indicator_background, BMP_TURN_INDICATOR_BACKGROUND, turn_indicator_needles, turn_indicator_failures,
    IMAGE_USE_TRANSPARENCY, 0, 0, 0)

// GLOBAL: P47D 0x20ec647c
ELEMENT_HEADER* turn_indicator_elements = &turn_indicator_background.header;

// GLOBAL: P47D 0x20ec6480
MOUSE_BEGIN(turn_indicator_mouse, HELPID_P47_TURN_BANK, 0, 0)
    MOUSE_PARENT(0, 0, 37, 74, HELP_NONE)
    MOUSE_PARENT(0, 37, 74, 74, HELP_NONE)
MOUSE_END
