#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME starter_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* starter_elements;
extern MOUSERECT starter_mouse[];

// GLOBAL: BF109E 0x20b05ea0
char starter_name[] = "Starter\0";

// GLOBAL: BF109E 0x20b05eb0
GAUGE_HEADER(37, starter_name, &starter_elements, starter_mouse, 0)

// Original: BF109e.gau 0x20b01850
// FUNCTION: BF109E 0x20b01850
double GetStarterPosition(MODULE_VAR* variable)
{
    return variable->var_value.n;
}

// GLOBAL: BF109E 0x20b05f20
ELEMENT_ICON starter_switch = {
    ELEMENT_START(ELEMENT_TYPE_ICON, BMP_STARTER_OFF, 0, 0, 0, 0, 0, 0,
        IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0),
    { RECIP_ENGINE1_STARTER }, GetStarterPosition, ICON_SWITCH_TYPE_STEP_TO, 0, 0, 0, 2
};

// Original: BF109e.gau 0x20b01860
// FUNCTION: BF109E 0x20b01860
int PressStarter(PIXPOINT* point, unsigned long flags)
{
    trigger_key_event(KEY_STARTER1_SET, 0);
    return TRUE;
}

// GLOBAL: BF109E 0x20b05fa8
ELEMENT_HEADER* starter_icons[] = { &starter_switch.header, 0 };

// GLOBAL: BF109E 0x20b05fb0
MAKE_STATIC(starter_background, BMP_STARTER_BACKGROUND, starter_icons, 0,
    IMAGE_USE_TRANSPARENCY | IMAGE_NO_STATIC_BLENDING, 0, 0, 0)

// GLOBAL: BF109E 0x20b0600c
ELEMENT_HEADER* starter_elements = &starter_background.header;

// GLOBAL: BF109E 0x20b06010
MOUSE_BEGIN(starter_mouse, HELPID_BF109_STARTER, 0, 0)
    MOUSE_CHILD_FUNCT(0, 0, 37, 31, CURSOR_HAND, MOUSE_LEFTSINGLE | MOUSE_DOWN_REPEAT, PressStarter)
MOUSE_END
