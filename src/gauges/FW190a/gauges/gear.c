#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME gear_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* gear_elements;
extern MOUSERECT gear_mouse[];

// GLOBAL: FW190A 0x20cb4c30
char gear_name[] = "Gear\0";

// GLOBAL: FW190A 0x20cb4c38
GAUGE_HEADER(51, gear_name, &gear_elements, gear_mouse, 0)

// Original: FW190a.gau 0x20cb13f0
// FUNCTION: FW190A 0x20cb13f0
double UpdateGear(ELEMENT_ICON* gear)
{
    if (gear->source_var.var_value.n == 0)
        return 0;
    if (gear->source_var.var_value.n > 16380)
        return 1;
    return -1;
}

// GLOBAL: FW190A 0x20cb4ca8
MAKE_ICON(gear_left, BMP_GEAR_UP, 0, 0,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 0, 0,
    GEAR_POS_LEFT, UpdateGear, ICON_SWITCH_TYPE_SET_CUR_ICON, 2, 0, 0)

// GLOBAL: FW190A 0x20cb4d30
ELEMENT_HEADER* gear_left_icons[] = { &gear_left.header, 0 };

// GLOBAL: FW190A 0x20cb4d38
MAKE_STATIC(gear_background, BMP_GEAR_BACKGROUND, gear_left_icons, 0,
    IMAGE_USE_TRANSPARENCY | IMAGE_NO_STATIC_BLENDING, 0, 0, 0)

// GLOBAL: FW190A 0x20cb4d94
ELEMENT_HEADER* gear_elements = &gear_background.header;

// GLOBAL: FW190A 0x20cb4d98
MOUSE_BEGIN(gear_mouse, HELPID_FW190A_GEAR, 0, 0)
    MOUSE_CHILD_EVENT(0, 0, 51, 28, CURSOR_HAND, MOUSE_LEFTSINGLE, KEY_GEAR_TOGGLE)
MOUSE_END
