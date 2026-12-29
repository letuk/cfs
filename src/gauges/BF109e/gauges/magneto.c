#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME magneto_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* magneto_elements;
extern MOUSERECT magneto_mouse[];
void InitializeMagnetos(GAUGEHDR* gauge, int service_id, unsigned int extra_data);

// GLOBAL: BF109E 0x20b05598
char magneto_name[] = "Magneto\0";

// GLOBAL: BF109E 0x20b055a8
GAUGE_HEADER(29, magneto_name, &magneto_elements, magneto_mouse, InitializeMagnetos)

// GLOBAL: BF109E 0x20b05618
MODULE_VAR left_magneto = { RECIP_ENGINE1_LEFT_MAGNETO };

// GLOBAL: BF109E 0x20b05638
MODULE_VAR right_magneto = { RECIP_ENGINE1_RIGHT_MAGNETO };

// GLOBAL: BF109E 0x20b05658
FAILURE_RECORD magneto_failures[] = {
    { FAIL_SYSTEM_ENGINE, FAIL_ACTION_NONE },
    { FAIL_NONE, FAIL_ACTION_NONE }
};

// Original: BF109e.gau 0x20b01460
// FUNCTION: BF109E 0x20b01460
int TurnMagnetoRight(PIXPOINT* point, unsigned long flags)
{
    lookup_var(&left_magneto);
    lookup_var(&right_magneto);

    // The upper click area sends no event when both magnetos are on.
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

// Original: BF109e.gau 0x20b01540
// FUNCTION: BF109E 0x20b01540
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

// Original: BF109e.gau 0x20b01620
// FUNCTION: BF109E 0x20b01620
void InitializeMagnetos(GAUGEHDR* gauge, int service_id, unsigned int extra_data)
{
    if (service_id == PANEL_SERVICE_PRE_INITIALIZE) {
        initialize_var(&left_magneto);
        initialize_var(&right_magneto);
    }
}

// Original: BF109e.gau 0x20b01650
// FUNCTION: BF109E 0x20b01650
double GetMagnetoPosition(MODULE_VAR* variable)
{
    double position = 0;

    lookup_var(&left_magneto);
    lookup_var(&right_magneto);

    if (left_magneto.var_value.n == 0 && right_magneto.var_value.n == 0)
        return 0;
    else if (left_magneto.var_value.n != 0 && right_magneto.var_value.n == 0)
        return 2;
    else if (left_magneto.var_value.n == 0 && right_magneto.var_value.n != 0)
        return 1;
    else if (left_magneto.var_value.n != 0 && right_magneto.var_value.n != 0)
        position = 3;
    return position;
}

// GLOBAL: BF109E 0x20b05670
ELEMENT_ICON magneto_switch = {
    ELEMENT_START(ELEMENT_TYPE_ICON, BMP_MAGNETO_OFF, 0, 0, 0, 0, 0, magneto_failures,
        IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0),
    { RECIP_ENGINE1_STARTER }, GetMagnetoPosition, ICON_SWITCH_TYPE_SET_CUR_ICON, 0, 0, 0, 4
};

// GLOBAL: BF109E 0x20b056f8
ELEMENT_HEADER* magneto_icons[] = { &magneto_switch.header, 0 };

// GLOBAL: BF109E 0x20b05700
MAKE_STATIC(magneto_background, BMP_MAGNETO_BACKGROUND, magneto_icons, 0,
    IMAGE_USE_TRANSPARENCY | IMAGE_NO_STATIC_BLENDING, 0, 0, 0)

// GLOBAL: BF109E 0x20b0575c
ELEMENT_HEADER* magneto_elements = &magneto_background.header;

// GLOBAL: BF109E 0x20b05760
MOUSE_BEGIN(magneto_mouse, HELPID_BF109_MAGNETO, 0, 0)
    MOUSE_CHILD_FUNCT(0, 0, 29, 41, CURSOR_UPARROW, MOUSE_LEFTSINGLE, TurnMagnetoRight)
    MOUSE_CHILD_FUNCT(0, 41, 29, 41, CURSOR_DOWNARROW, MOUSE_LEFTSINGLE, TurnMagnetoLeft)
MOUSE_END
