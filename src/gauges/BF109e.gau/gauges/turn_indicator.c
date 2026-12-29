#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME turn_indicator_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* turn_indicator_elements;
extern MOUSERECT turn_indicator_mouse[];

// Heading rate.
// GLOBAL: BF109E 0x20b06408
NONLINEARITY turn_indicator_scale[] = {
    { { 14, 26 }, -1092, 0 },
    { { 20, 18 }, -546, 0 },
    { { 35, 8 }, 0, 0 },
    { { 49, 18 }, 546, 0 },
    { { 54, 25 }, 1092, 0 }
};

// GLOBAL: BF109E 0x20b06480
char turn_indicator_name[] = "Turn_Indicator\0";

// GLOBAL: BF109E 0x20b06490
GAUGE_HEADER(72, turn_indicator_name, &turn_indicator_elements, turn_indicator_mouse, 0)

// GLOBAL: BF109E 0x20b06500
FAILURE_RECORD turn_indicator_failures[] = {
    { FAIL_GAUGE_TURN_COORDINATOR, FAIL_ACTION_FREEZE },
    { FAIL_SYSTEM_ELECTRICAL, FAIL_ACTION_ZERO },
    { FAIL_NONE, FAIL_ACTION_NONE }
};

// Original: BF109e.gau 0x20b018c0
// FUNCTION: BF109E 0x20b018c0
double UpdateTurnBall(MODULE_VAR* variable)
{
    // The vertical offset uses the magnitude of the lateral displacement.
    if (variable->var_value.n < 0)
        variable->var_value.n *= -1;
    return variable->var_value.n;
}

// GLOBAL: BF109E 0x20b06528
ELEMENT_SLIDER turn_indicator_ball = {
    ELEMENT_START(ELEMENT_TYPE_SLIDER, BMP_TURN_INDICATOR_BALL, 33, 46, 0, 0, 0, 0,
        IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0),
    { TURN_COORDINATOR_BALL_POS }, 0, 9 / 64.0, 0,
    { TURN_COORDINATOR_BALL_POS }, UpdateTurnBall, -1 / 64.0
};

// GLOBAL: BF109E 0x20b065d8
ELEMENT_HEADER* turn_indicator_balls[] = { &turn_indicator_ball.header, 0 };

// Original: BF109e.gau 0x20b018f0
// FUNCTION: BF109E 0x20b018f0
double UpdateTurnNeedle(MODULE_VAR* variable)
{
    if (variable->var_value.n > 1092)
        return 1092;
    if (variable->var_value.n < -1092)
        return -1092;
    return variable->var_value.n;
}

// GLOBAL: BF109E 0x20b065e0
ELEMENT_NEEDLE turn_indicator_needle = {
    ELEMENT_START(ELEMENT_TYPE_NEEDLE, BMP_TURN_INDICATOR_NEEDLE, 35, 61, 3, 3,
        turn_indicator_balls, turn_indicator_failures, IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0),
    { DELTA_HEADING_RATE }, UpdateTurnNeedle, 0, 0, 0,
    { 30, 2 }, turn_indicator_scale, 5, 1
};

// GLOBAL: BF109E 0x20b066c8
ELEMENT_HEADER* turn_indicator_needles[] = { &turn_indicator_needle.header, 0 };

// GLOBAL: BF109E 0x20b066d0
MAKE_STATIC(turn_indicator_background, BMP_TURN_INDICATOR_BACKGROUND, turn_indicator_needles, turn_indicator_failures,
    IMAGE_USE_TRANSPARENCY, 0, 0, 0)

// GLOBAL: BF109E 0x20b0672c
ELEMENT_HEADER* turn_indicator_elements = &turn_indicator_background.header;

// GLOBAL: BF109E 0x20b06730
MOUSE_BEGIN(turn_indicator_mouse, HELPID_BF109_TURN_BANK, 0, 0)
    MOUSE_PARENT(0, 0, 36, 72, HELP_NONE)
    MOUSE_PARENT(0, 36, 72, 72, HELP_NONE)
MOUSE_END
