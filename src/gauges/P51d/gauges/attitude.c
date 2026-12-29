#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME attitude_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* attitude_elements;
extern MOUSERECT attitude_mouse[];
extern ELEMENT_HEADER* attitude_bank_children[2];
void AttitudeService(GAUGEHDR* gauge, int service_id, unsigned int extra_data);

// GLOBAL: P51D 0x20fc3880
char attitude_name[] = "Attitude\0";

// GLOBAL: P51D 0x20fc3890
GAUGE_HEADER(66, attitude_name, &attitude_elements, attitude_mouse, AttitudeService)

// GLOBAL: P51D 0x20fc3900
FAILURE_RECORD attitude_failures[] = {
    { FAIL_GAUGE_ATTITUDE, FAIL_ACTION_NONE },
    { FAIL_NONE, FAIL_ACTION_NONE }
};

// Original: P51d.gau 0x20fc10c0
// FUNCTION: P51D 0x20fc10c0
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

// Original: P51d.gau 0x20fc1110
// FUNCTION: P51D 0x20fc1110
double UpdateAttitudePitch(ELEMENT_SPRITE* horizon)
{
    if (horizon->source_var_y.var_value.n > 50)
        return 50;
    if (horizon->source_var_y.var_value.n < -50)
        return -50;
    return horizon->source_var_y.var_value.n;
}

// GLOBAL: P51D 0x20fc3918
MAKE_SPRITE(attitude_bank, BMP_ATTITUDE_BANK, attitude_bank_children, attitude_failures,
    IMAGE_USE_TRANSPARENCY, 0, 0, 0, 32, 32, 4, 4,
    MODULE_VAR_NONE, 0, 1, MODULE_VAR_NONE, 0, 1, ATTITUDE_INDICATOR_BANK_DEGREES, 0, -1)

// GLOBAL: P51D 0x20fc3a60
ELEMENT_HEADER* attitude_banks[] = { &attitude_bank.header, 0 };

// GLOBAL: P51D 0x20fc3a68
MAKE_SPRITE(attitude_horizon, BMP_ATTITUDE_HORIZON, attitude_banks, attitude_failures,
    IMAGE_USE_TRANSPARENCY, 0, 0, 0, 32, 32, 4, 4,
    MODULE_VAR_NONE, 0, 1, ATTITUDE_INDICATOR_PITCH_DEGREES, UpdateAttitudePitch, 2,
    ATTITUDE_INDICATOR_BANK_DEGREES, 0, -1)

// GLOBAL: P51D 0x20fc3bb0
ELEMENT_HEADER* attitude_horizons[] = { &attitude_horizon.header, 0 };

// GLOBAL: P51D 0x20fc3bb8
MAKE_STATIC(attitude_background, BMP_ATTITUDE_BACKGROUND, attitude_horizons, attitude_failures,
    IMAGE_USE_TRANSPARENCY, 0, 0, 0)

// GLOBAL: P51D 0x20fc3c14
ELEMENT_HEADER* attitude_elements = &attitude_background.header;

// GLOBAL: P51D 0x20fc3c18
MOUSE_BEGIN(attitude_mouse, HELPID_P51_ATTITUDE, 0, 0)
MOUSE_END

// The bank sprite has an empty child list in .bss.
// GLOBAL: P51D 0x20fc6bd0
ELEMENT_HEADER* attitude_bank_children[2];
