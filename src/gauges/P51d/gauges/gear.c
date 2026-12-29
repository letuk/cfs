#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME gear_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* gear_elements;
extern MOUSERECT gear_mouse[];

// GLOBAL: P51D 0x20fc4d18
char gear_name[] = "Gear\0";

// GLOBAL: P51D 0x20fc4d20
GAUGE_HEADER(63, gear_name, &gear_elements, gear_mouse, 0)

// Original: P51d.gau 0x20fc13d0
// FUNCTION: P51D 0x20fc13d0
double UpdateGear(ELEMENT_ICON* gear)
{
    if (gear->source_var.var_value.n == 0)
        return 0;
    if (gear->source_var.var_value.n > 16380)
        return 1;
    return -1;
}

// GLOBAL: P51D 0x20fc4d90
MAKE_ICON(gear, BMP_GEAR_UP, 0, 0,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 0, 0,
    GEAR_POS_LEFT, UpdateGear, ICON_SWITCH_TYPE_SET_CUR_ICON, 2, 0, 0)

// GLOBAL: P51D 0x20fc4e18
ELEMENT_HEADER* gear_icons[] = { &gear.header, 0 };

// GLOBAL: P51D 0x20fc4e20
MAKE_STATIC(gear_background, BMP_GEAR_BACKGROUND, gear_icons, 0,
    IMAGE_USE_TRANSPARENCY | IMAGE_NO_STATIC_BLENDING, 0, 0, 0)

// GLOBAL: P51D 0x20fc4e7c
ELEMENT_HEADER* gear_elements = &gear_background.header;

// GLOBAL: P51D 0x20fc4e80
MOUSE_BEGIN(gear_mouse, HELPID_P51_GEAR, 0, 0)
    MOUSE_CHILD_EVENT(0, 0, 63, 22, CURSOR_HAND, MOUSE_LEFTSINGLE, KEY_GEAR_TOGGLE)
MOUSE_END
