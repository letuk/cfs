#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME starter_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* starter_elements;
extern MOUSERECT starter_mouse[];

// GLOBAL: P51D 0x20fc5978
char starter_name[] = "Starter\0";

// GLOBAL: P51D 0x20fc5988
GAUGE_HEADER(16, starter_name, &starter_elements, starter_mouse, 0)

// Original: P51d.gau 0x20fc1800
// FUNCTION: P51D 0x20fc1800
double GetStarterPosition(MODULE_VAR* variable)
{
    return variable->var_value.n;
}

// Original: P51d.gau 0x20fc1810
// FUNCTION: P51D 0x20fc1810
int PressStarter(PIXPOINT* point, unsigned long flags)
{
    trigger_key_event(KEY_STARTER1_SET, 0);
    return TRUE;
}

// GLOBAL: P51D 0x20fc59f8
ELEMENT_ICON starter_switch = {
    ELEMENT_START(ELEMENT_TYPE_ICON, BMP_STARTER_OFF, 0, 0, 0, 0, 0, 0,
        IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0),
    { RECIP_ENGINE1_STARTER }, GetStarterPosition, ICON_SWITCH_TYPE_STEP_TO, 0, 0, 0, 2
};

// GLOBAL: P51D 0x20fc5a80
ELEMENT_HEADER* starter_icons[] = { &starter_switch.header, 0 };

// GLOBAL: P51D 0x20fc5a88
MAKE_STATIC(starter_background, BMP_STARTER_BACKGROUND, starter_icons, 0,
    IMAGE_USE_TRANSPARENCY | IMAGE_NO_STATIC_BLENDING, 0, 0, 0)

// GLOBAL: P51D 0x20fc5ae4
ELEMENT_HEADER* starter_elements = &starter_background.header;

// GLOBAL: P51D 0x20fc5ae8
MOUSE_BEGIN(starter_mouse, HELPID_P51_STARTER, 0, 0)
    MOUSE_CHILD_FUNCT(0, 0, 16, 41, CURSOR_HAND, MOUSE_LEFTSINGLE | MOUSE_DOWN_REPEAT, PressStarter)
MOUSE_END
