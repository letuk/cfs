#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME magneto_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* magneto_elements;
extern MOUSERECT magneto_mouse[];
void InitializeMagnetos(GAUGEHDR* gauge, int service_id, unsigned int extra_data);

// GLOBAL: P51D 0x20fc51c0
char magneto_name[] = "Magneto\0";

// GLOBAL: P51D 0x20fc51d0
GAUGE_HEADER(46, magneto_name, &magneto_elements, magneto_mouse, InitializeMagnetos)

// GLOBAL: P51D 0x20fc5240
MODULE_VAR left_magneto = { RECIP_ENGINE1_LEFT_MAGNETO };

// GLOBAL: P51D 0x20fc5260
MODULE_VAR right_magneto = { RECIP_ENGINE1_RIGHT_MAGNETO };

// GLOBAL: P51D 0x20fc5280
FAILURE_RECORD magneto_failures[] = {
    { FAIL_SYSTEM_ENGINE, FAIL_ACTION_NONE },
    { FAIL_NONE, FAIL_ACTION_NONE }
};

// Original: P51d.gau 0x20fc1430
// FUNCTION: P51D 0x20fc1430
int TurnMagnetoRight(PIXPOINT* point, unsigned long flags)
{
    lookup_var(&left_magneto);
    lookup_var(&right_magneto);

    // The left click area sends no event when both magnetos are on.
    if (left_magneto.var_value.n == 0 && right_magneto.var_value.n == 0)
        trigger_key_event(KEY_MAGNETO1_LEFT, 0);
    else if (left_magneto.var_value.n != 0 && right_magneto.var_value.n == 0) {
        trigger_key_event(KEY_MAGNETO1_RIGHT, 0);
        trigger_key_event(KEY_MAGNETO1_LEFT, 0);
    }
    else if (left_magneto.var_value.n == 0 && right_magneto.var_value.n != 0)
        trigger_key_event(KEY_MAGNETO1_LEFT, 0);
    return TRUE;
}

// Original: P51d.gau 0x20fc1510
// FUNCTION: P51D 0x20fc1510
int TurnMagnetoLeft(PIXPOINT* point, unsigned long flags)
{
    lookup_var(&left_magneto);
    lookup_var(&right_magneto);

    if (left_magneto.var_value.n != 0 && right_magneto.var_value.n == 0)
        trigger_key_event(KEY_MAGNETO1_LEFT, 0);
    else if (left_magneto.var_value.n == 0 && right_magneto.var_value.n != 0) {
        trigger_key_event(KEY_MAGNETO1_LEFT, 0);
        trigger_key_event(KEY_MAGNETO1_RIGHT, 0);
    }
    else if (left_magneto.var_value.n != 0 && right_magneto.var_value.n != 0)
        trigger_key_event(KEY_MAGNETO1_LEFT, 0);
    return TRUE;
}

// Original: P51d.gau 0x20fc15f0
// FUNCTION: P51D 0x20fc15f0
void InitializeMagnetos(GAUGEHDR* gauge, int service_id, unsigned int extra_data)
{
    if (service_id == PANEL_SERVICE_PRE_INITIALIZE) {
        initialize_var(&left_magneto);
        initialize_var(&right_magneto);
    }
}

// Original: P51d.gau 0x20fc1620
// FUNCTION: P51D 0x20fc1620
double GetMagnetoPosition(MODULE_VAR* variable)
{
    double position = 0;

    lookup_var(&left_magneto);
    lookup_var(&right_magneto);

    if (left_magneto.var_value.n == 0 && right_magneto.var_value.n == 0)
        return 0;
    else if (left_magneto.var_value.n != 0 && right_magneto.var_value.n == 0)
        return 1;
    else if (left_magneto.var_value.n == 0 && right_magneto.var_value.n != 0)
        return 2;
    else if (left_magneto.var_value.n != 0 && right_magneto.var_value.n != 0)
        position = 3;
    return position;
}

// GLOBAL: P51D 0x20fc5298
ELEMENT_ICON magneto_switch = {
    ELEMENT_START(ELEMENT_TYPE_ICON, BMP_MAGNETO_OFF, 0, 0, 0, 0, 0, magneto_failures,
        IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0),
    { RECIP_ENGINE1_STARTER }, GetMagnetoPosition, ICON_SWITCH_TYPE_SET_CUR_ICON, 0, 0, 0, 4
};

// GLOBAL: P51D 0x20fc5320
ELEMENT_HEADER* magneto_icons[] = { &magneto_switch.header, 0 };

// GLOBAL: P51D 0x20fc5328
MAKE_STATIC(magneto_background, BMP_MAGNETO_BACKGROUND, magneto_icons, 0,
    IMAGE_USE_TRANSPARENCY | IMAGE_NO_STATIC_BLENDING, 0, 0, 0)

// GLOBAL: P51D 0x20fc5384
ELEMENT_HEADER* magneto_elements = &magneto_background.header;

// GLOBAL: P51D 0x20fc5388
MOUSE_BEGIN(magneto_mouse, HELPID_P51_MAGNETO, 0, 0)
    MOUSE_CHILD_FUNCT(0, 0, 23, 45, CURSOR_UPARROW, MOUSE_LEFTSINGLE, TurnMagnetoRight)
    MOUSE_CHILD_FUNCT(23, 0, 23, 45, CURSOR_DOWNARROW, MOUSE_LEFTSINGLE, TurnMagnetoLeft)
MOUSE_END
