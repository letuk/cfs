#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME attitude_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* attitude_elements;
extern MOUSERECT attitude_mouse[];
void AttitudeService(GAUGEHDR* gauge, int service_id, unsigned int extra_data);

// GLOBAL: BF109E 0x20b03790
char attitude_name[] = "Attitude\0";

// GLOBAL: BF109E 0x20b037a0
GAUGE_HEADER(79, attitude_name, &attitude_elements, attitude_mouse, AttitudeService)

// Original: BF109e.gau 0x20b010e0
// FUNCTION: BF109E 0x20b010e0
void AttitudeService(GAUGEHDR* gauge, int service_id, unsigned int extra_data)
{
    if (service_id == PANEL_SERVICE_PRE_INITIALIZE && gauge->parameters &&
        strstr(_strupr(gauge->parameters), "FORCE_TRANS")) {
        ELEMENT_HEADER* background = *gauge->elements_list;
        ELEMENT_HEADER* horizon = *background->next_element;
        ELEMENT_HEADER* bank = *horizon->next_element;
        bank->image_flags |= IMAGE_CONTAINS_NO_MASK | IMAGE_SPRITE_FORCE_TRANS;
    }
}

// GLOBAL: BF109E 0x20b03810
FAILURE_RECORD attitude_failures[] = {
    { FAIL_GAUGE_ATTITUDE, FAIL_ACTION_NONE },
    { FAIL_NONE, FAIL_ACTION_NONE }
};

// Original: BF109e.gau 0x20b01130
// FUNCTION: BF109E 0x20b01130
double UpdateAttitudePitch(ELEMENT_SPRITE* horizon)
{
    if (horizon->source_var_y.var_value.n > 50)
        return 50;
    if (horizon->source_var_y.var_value.n < -50)
        return -50;
    return horizon->source_var_y.var_value.n;
}

// Original: BF109e.gau 0x20b01170
// FUNCTION: BF109E 0x20b01170
double UpdateAttitudeBall(ELEMENT_SLIDER* ball)
{
    if (ball->source_var_y.var_value.n < 0)
        ball->source_var_y.var_value.n *= -1.0;
    return ball->source_var_y.var_value.n;
}

// GLOBAL: BF109E 0x20b03828
MAKE_SLIDER(attitude_ball, BMP_ATTITUDE_BALL, 0, 0,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 37, 59,
    TURN_COORDINATOR_BALL_POS, 0, 0.1171875,
    TURN_COORDINATOR_BALL_POS, UpdateAttitudeBall, -0.015625)

// GLOBAL: BF109E 0x20b038d8
ELEMENT_HEADER* attitude_balls[] = { &attitude_ball.header, 0 };

// GLOBAL: BF109E 0x20b038e0
MAKE_SPRITE(attitude_bank, BMP_ATTITUDE_BANK, attitude_balls, attitude_failures,
    IMAGE_USE_TRANSPARENCY, 0, 0, 0, 39, 39, 4, 4,
    MODULE_VAR_NONE, 0, 1, MODULE_VAR_NONE, 0, 1, ATTITUDE_INDICATOR_BANK_DEGREES, 0, -1)

// GLOBAL: BF109E 0x20b03a28
ELEMENT_HEADER* attitude_banks[] = { &attitude_bank.header, 0 };

// GLOBAL: BF109E 0x20b03a30
MAKE_SPRITE(attitude_horizon, BMP_ATTITUDE_HORIZON, attitude_banks, attitude_failures,
    IMAGE_USE_TRANSPARENCY, 0, 0, 0, 39, 39, 4, 4,
    MODULE_VAR_NONE, 0, 1, ATTITUDE_INDICATOR_PITCH_DEGREES, UpdateAttitudePitch, 2,
    ATTITUDE_INDICATOR_BANK_DEGREES, 0, -1)

// GLOBAL: BF109E 0x20b03b78
ELEMENT_HEADER* attitude_horizons[] = { &attitude_horizon.header, 0 };

// GLOBAL: BF109E 0x20b03b80
MAKE_STATIC(attitude_background, BMP_ATTITUDE_BACKGROUND, attitude_horizons, attitude_failures,
    IMAGE_USE_TRANSPARENCY, 0, 0, 0)

// GLOBAL: BF109E 0x20b03bdc
ELEMENT_HEADER* attitude_elements = &attitude_background.header;

// GLOBAL: BF109E 0x20b03be0
MOUSE_BEGIN(attitude_mouse, HELPID_BF109_TURN_BANK, 0, 0)
MOUSE_END
