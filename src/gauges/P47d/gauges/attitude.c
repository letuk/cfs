#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME attitude_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* attitude_elements;
extern MOUSERECT attitude_mouse[];
void AttitudeService(GAUGEHDR* gauge, int service_id, unsigned int extra_data);
extern ELEMENT_HEADER* attitude_bank_elements[];

// GLOBAL: P47D 0x20ec3898
char attitude_name[] = "Attitude\0";

// GLOBAL: P47D 0x20ec38a8
GAUGE_HEADER(70, attitude_name, &attitude_elements, attitude_mouse, AttitudeService)

// GLOBAL: P47D 0x20ec3918
FAILURE_RECORD attitude_failures[] = {
    { FAIL_GAUGE_ATTITUDE, FAIL_ACTION_NONE },
    { FAIL_NONE, FAIL_ACTION_NONE }
};

// Original: P47d.gau 0x20ec10c0
// FUNCTION: P47D 0x20ec10c0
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

// Original: P47d.gau 0x20ec1110
// FUNCTION: P47D 0x20ec1110
double UpdateAttitudePitch(ELEMENT_SPRITE* horizon)
{
    if (horizon->source_var_y.var_value.n > 50)
        return 50;
    if (horizon->source_var_y.var_value.n < -50)
        return -50;
    return horizon->source_var_y.var_value.n;
}

// GLOBAL: P47D 0x20ec3930
MAKE_SPRITE(attitude_bank, BMP_ATTITUDE_BANK, attitude_bank_elements, attitude_failures,
    IMAGE_USE_TRANSPARENCY, 0, 0, 0, 35, 35, 4.5, 4.5,
    MODULE_VAR_NONE, 0, 1, MODULE_VAR_NONE, 0, 1,
    ATTITUDE_INDICATOR_BANK_DEGREES, 0, -1)

// GLOBAL: P47D 0x20ec3a78
ELEMENT_HEADER* attitude_banks[] = { &attitude_bank.header, 0 };

// GLOBAL: P47D 0x20ec3a80
MAKE_SPRITE(attitude_horizon, BMP_ATTITUDE_HORIZON, attitude_banks, attitude_failures,
    IMAGE_USE_TRANSPARENCY, 0, 0, 0, 35, 35, 4.5, 4.5,
    MODULE_VAR_NONE, 0, 1, ATTITUDE_INDICATOR_PITCH_DEGREES, UpdateAttitudePitch, 2,
    ATTITUDE_INDICATOR_BANK_DEGREES, 0, -1)

// GLOBAL: P47D 0x20ec3bc8
ELEMENT_HEADER* attitude_horizons[] = { &attitude_horizon.header, 0 };

// GLOBAL: P47D 0x20ec3bd0
MAKE_STATIC(attitude_background, BMP_ATTITUDE_BACKGROUND, attitude_horizons, attitude_failures,
    IMAGE_USE_TRANSPARENCY, 0, 0, 0)

// GLOBAL: P47D 0x20ec3c2c
ELEMENT_HEADER* attitude_elements = &attitude_background.header;

// GLOBAL: P47D 0x20ec3c30
MOUSE_BEGIN(attitude_mouse, HELPID_P47_ATTITUDE, 0, 0)
MOUSE_END

// The bank sprite points to an empty list in uninitialized storage.
// GLOBAL: P47D 0x20ec6ef0
ELEMENT_HEADER* attitude_bank_elements[2];
