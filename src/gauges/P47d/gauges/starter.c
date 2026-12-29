#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME starter_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* starter_elements;
extern MOUSERECT starter_mouse[];

// GLOBAL: P47D 0x20ec5c98
char starter_name[] = "Starter\0";

// GLOBAL: P47D 0x20ec5ca8
GAUGE_HEADER(35, starter_name, &starter_elements, starter_mouse, 0)

// Original: P47d.gau 0x20ec1840
// FUNCTION: P47D 0x20ec1840
double GetStarterPosition(MODULE_VAR* variable)
{
    return variable->var_value.n;
}

// Original: P47d.gau 0x20ec1850
// FUNCTION: P47D 0x20ec1850
int PressStarter(PIXPOINT* point, unsigned long flags)
{
    trigger_key_event(KEY_STARTER1_SET, 0);
    return TRUE;
}

// GLOBAL: P47D 0x20ec5d18
ELEMENT_ICON starter_switch = {
    ELEMENT_START(ELEMENT_TYPE_ICON, BMP_STARTER_OFF, 0, 0, 0, 0,
        0, 0, IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0),
    { RECIP_ENGINE1_STARTER }, GetStarterPosition, ICON_SWITCH_TYPE_STEP_TO, 0, 0, 0, 2
};

// GLOBAL: P47D 0x20ec5da0
ELEMENT_HEADER* starter_icons[] = { &starter_switch.header, 0 };

// GLOBAL: P47D 0x20ec5da8
MAKE_STATIC(starter_background, BMP_STARTER_BACKGROUND, starter_icons, 0,
    IMAGE_USE_TRANSPARENCY | IMAGE_NO_STATIC_BLENDING, 0, 0, 0)

// GLOBAL: P47D 0x20ec5e04
ELEMENT_HEADER* starter_elements = &starter_background.header;

// GLOBAL: P47D 0x20ec5e08
MOUSE_BEGIN(starter_mouse, HELPID_P47_STARTER, 0, 0)
    MOUSE_CHILD_FUNCT(0, 0, 35, 38, CURSOR_HAND,
        MOUSE_LEFTSINGLE | MOUSE_DOWN_REPEAT, PressStarter)
MOUSE_END
