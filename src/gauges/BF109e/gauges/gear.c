#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME gear_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* gear_elements;
extern MOUSERECT gear_mouse[];

// GLOBAL: BF109E 0x20b04c98
char gear_name[] = "Gear\0";

// GLOBAL: BF109E 0x20b04ca0
GAUGE_HEADER(56, gear_name, &gear_elements, gear_mouse, 0)

// Original: BF109e.gau 0x20b01380
// FUNCTION: BF109E 0x20b01380
double UpdateGear(ELEMENT_ICON* gear)
{
    if (gear->source_var.var_value.n == 0)
        return 0;
    if (gear->source_var.var_value.n > 16380)
        return 1;
    return -1;
}

// GLOBAL: BF109E 0x20b04d10
MAKE_ICON(gear_right, BMP_GEAR_RIGHT_UP, 0, 0,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 0, 0,
    GEAR_POS_RIGHT, UpdateGear, ICON_SWITCH_TYPE_SET_CUR_ICON, 2, 0, 0)

// GLOBAL: BF109E 0x20b04d98
ELEMENT_HEADER* gear_right_icons[] = { &gear_right.header, 0 };

// GLOBAL: BF109E 0x20b04da0
MAKE_ICON(gear_left, BMP_GEAR_LEFT_UP, gear_right_icons, 0,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 0, 0,
    GEAR_POS_LEFT, UpdateGear, ICON_SWITCH_TYPE_SET_CUR_ICON, 2, 0, 0)

// GLOBAL: BF109E 0x20b04e28
ELEMENT_HEADER* gear_left_icons[] = { &gear_left.header, 0 };

// GLOBAL: BF109E 0x20b04e30
MAKE_STATIC(gear_background, BMP_GEAR_BACKGROUND, gear_left_icons, 0,
    IMAGE_USE_TRANSPARENCY | IMAGE_NO_STATIC_BLENDING, 0, 0, 0)

// GLOBAL: BF109E 0x20b04e8c
ELEMENT_HEADER* gear_elements = &gear_background.header;

// GLOBAL: BF109E 0x20b04e90
MOUSE_BEGIN(gear_mouse, HELPID_BF109_GEAR, 0, 0)
    MOUSE_CHILD_EVENT(0, 0, 56, 57, CURSOR_HAND, MOUSE_LEFTSINGLE, KEY_GEAR_TOGGLE)
MOUSE_END
