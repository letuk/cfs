#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME attitude_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* attitude_elements;
extern MOUSERECT attitude_mouse[];
void AttitudeService(GAUGEHDR* gauge, int service_id, unsigned int extra_data);

// GLOBAL: FW190A 0x20cb37a8
char attitude_name[] = "Attitude\0";

// GLOBAL: FW190A 0x20cb37b8
GAUGE_HEADER(79, attitude_name, &attitude_elements, attitude_mouse, AttitudeService)

// Original: FW190a.gau 0x20cb10e0
// FUNCTION: FW190A 0x20cb10e0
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

// GLOBAL: FW190A 0x20cb3828
FAILURE_RECORD attitude_failures[] = {
    { FAIL_GAUGE_ATTITUDE, FAIL_ACTION_NONE },
    { FAIL_NONE, FAIL_ACTION_NONE }
};

// Original: FW190a.gau 0x20cb1130
// FUNCTION: FW190A 0x20cb1130
double UpdateAttitudePitch(ELEMENT_SPRITE* horizon)
{
    if (horizon->source_var_y.var_value.n > 50)
        return 50;
    if (horizon->source_var_y.var_value.n < -50)
        return -50;
    return horizon->source_var_y.var_value.n;
}

// Original: FW190a.gau 0x20cb1170
// FUNCTION: FW190A 0x20cb1170
double UpdateAttitudeBall(ELEMENT_SLIDER* ball)
{
    if (ball->source_var_y.var_value.n < 0)
        ball->source_var_y.var_value.n *= -1.0;
    return ball->source_var_y.var_value.n;
}

// GLOBAL: FW190A 0x20cb3840
MAKE_SLIDER(attitude_ball, BMP_ATTITUDE_BALL, 0, 0,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 37, 59,
    TURN_COORDINATOR_BALL_POS, 0, 0.1171875,
    TURN_COORDINATOR_BALL_POS, UpdateAttitudeBall, -0.015625)

// GLOBAL: FW190A 0x20cb38f0
ELEMENT_HEADER* attitude_balls[] = { &attitude_ball.header, 0 };

// GLOBAL: FW190A 0x20cb38f8
MAKE_SPRITE(attitude_bank, BMP_ATTITUDE_BANK, attitude_balls, attitude_failures,
    IMAGE_USE_TRANSPARENCY, 0, 0, 0, 39, 39, 4, 4,
    MODULE_VAR_NONE, 0, 1, MODULE_VAR_NONE, 0, 1, ATTITUDE_INDICATOR_BANK_DEGREES, 0, -1)

// GLOBAL: FW190A 0x20cb3a40
ELEMENT_HEADER* attitude_banks[] = { &attitude_bank.header, 0 };

// GLOBAL: FW190A 0x20cb3a48
MAKE_SPRITE(attitude_horizon, BMP_ATTITUDE_HORIZON, attitude_banks, attitude_failures,
    IMAGE_USE_TRANSPARENCY, 0, 0, 0, 39, 39, 4, 4,
    MODULE_VAR_NONE, 0, 1, ATTITUDE_INDICATOR_PITCH_DEGREES, UpdateAttitudePitch, 2,
    ATTITUDE_INDICATOR_BANK_DEGREES, 0, -1)

// GLOBAL: FW190A 0x20cb3b90
ELEMENT_HEADER* attitude_horizons[] = { &attitude_horizon.header, 0 };

// GLOBAL: FW190A 0x20cb3b98
MAKE_STATIC(attitude_background, BMP_ATTITUDE_BACKGROUND, attitude_horizons, attitude_failures,
    IMAGE_USE_TRANSPARENCY, 0, 0, 0)

// GLOBAL: FW190A 0x20cb3bf4
ELEMENT_HEADER* attitude_elements = &attitude_background.header;

// GLOBAL: FW190A 0x20cb3bf8
MOUSE_BEGIN(attitude_mouse, HELPID_FW190A_ATTITUDE, 0, 0)
MOUSE_END
