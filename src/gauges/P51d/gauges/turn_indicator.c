#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME turn_indicator_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* turn_indicator_elements;
extern MOUSERECT turn_indicator_mouse[];

// Heading rate.
// GLOBAL: P51D 0x20fc5e38
NONLINEARITY turn_indicator_scale[] = {
    { { 16, 18 }, -1092, 0 },
    { { 26, 15 }, -546, 0 },
    { { 32, 16 }, 0, 0 },
    { { 39, 15 }, 546, 0 },
    { { 52, 19 }, 1092, 0 }
};

// GLOBAL: P51D 0x20fc5eb0
char turn_indicator_name[] = "Turn_Indicator\0";

// GLOBAL: P51D 0x20fc5ec0
GAUGE_HEADER(66, turn_indicator_name, &turn_indicator_elements, turn_indicator_mouse, 0)

// GLOBAL: P51D 0x20fc5f30
FAILURE_RECORD turn_indicator_failures[] = {
    { FAIL_GAUGE_TURN_COORDINATOR, FAIL_ACTION_FREEZE },
    { FAIL_SYSTEM_ELECTRICAL, FAIL_ACTION_ZERO },
    { FAIL_NONE, FAIL_ACTION_NONE }
};

// Original: P51d.gau 0x20fc1870
// FUNCTION: P51D 0x20fc1870
double UpdateTurnBall(MODULE_VAR* variable)
{
    // The vertical offset uses the magnitude of the lateral displacement.
    if (variable->var_value.n < 0)
        variable->var_value.n *= -1;
    return variable->var_value.n;
}

// Original: P51d.gau 0x20fc18a0
// FUNCTION: P51D 0x20fc18a0
double UpdateTurnNeedle(MODULE_VAR* variable)
{
    if (variable->var_value.n > 1092)
        return 1092;
    if (variable->var_value.n < -1092)
        return -1092;
    return variable->var_value.n;
}

// GLOBAL: P51D 0x20fc5f58
ELEMENT_SLIDER turn_indicator_ball = {
    ELEMENT_START(ELEMENT_TYPE_SLIDER, BMP_TURN_INDICATOR_BALL, 30, 38, 0, 0, 0, 0,
        IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0),
    { TURN_COORDINATOR_BALL_POS }, 0, 9 / 64.0, 0,
    { TURN_COORDINATOR_BALL_POS }, UpdateTurnBall, -1 / 32.0
};

// GLOBAL: P51D 0x20fc6008
ELEMENT_HEADER* turn_indicator_balls[] = { &turn_indicator_ball.header, 0 };

// GLOBAL: P51D 0x20fc6010
ELEMENT_NEEDLE turn_indicator_needle = {
    ELEMENT_START(ELEMENT_TYPE_NEEDLE, BMP_TURN_INDICATOR_NEEDLE, 32, 35, 2, 2,
        turn_indicator_balls, turn_indicator_failures, IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0),
    { DELTA_HEADING_RATE }, UpdateTurnNeedle, 0, 0, 0,
    { 55, 4 }, turn_indicator_scale, 5, 1
};

// GLOBAL: P51D 0x20fc60f8
ELEMENT_HEADER* turn_indicator_needles[] = { &turn_indicator_needle.header, 0 };

// GLOBAL: P51D 0x20fc6100
MAKE_STATIC(turn_indicator_background, BMP_TURN_INDICATOR_BACKGROUND, turn_indicator_needles, turn_indicator_failures,
    IMAGE_USE_TRANSPARENCY, 0, 0, 0)

// GLOBAL: P51D 0x20fc615c
ELEMENT_HEADER* turn_indicator_elements = &turn_indicator_background.header;

// GLOBAL: P51D 0x20fc6160
MOUSE_BEGIN(turn_indicator_mouse, HELPID_P51_TURN_BANK, 0, 0)
    MOUSE_PARENT(0, 0, 33, 66, HELP_NONE)
    MOUSE_PARENT(0, 33, 66, 66, HELP_NONE)
MOUSE_END
