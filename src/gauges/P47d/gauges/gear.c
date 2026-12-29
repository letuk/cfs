#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME gear_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* gear_elements;
extern MOUSERECT gear_mouse[];
extern FAILURE_RECORD fuel_failures[];

// Flap extension in percent.
// GLOBAL: P47D 0x20ec4da0
NONLINEARITY gear_flaps_scale[] = {
    { { 19, 16 }, 0, 0 },
    { { 42, 17 }, 100, 0 }
};

// GLOBAL: P47D 0x20ec4dd0
char gear_name[] = "Gear\0";

// GLOBAL: P47D 0x20ec4dd8
GAUGE_HEADER(62, gear_name, &gear_elements, gear_mouse, 0)

// Original: P47d.gau 0x20ec13f0
// FUNCTION: P47D 0x20ec13f0
double UpdateGear(ELEMENT_ICON* gear)
{
    if (gear->source_var.var_value.n == 0)
        return 0;
    if (gear->source_var.var_value.n > 16380)
        return 1;
    return -1;
}

// Original: P47d.gau 0x20ec1430
// FUNCTION: P47D 0x20ec1430
double UpdateFlaps(ELEMENT_NEEDLE* needle)
{
    needle->source_var.var_value.n *= 100 / 16384.0;
    return needle->source_var.var_value.n;
}

// The flaps needle shares the fuel gauge failure records.
// GLOBAL: P47D 0x20ec4e48
MAKE_NEEDLE(gear_flaps_needle, BMP_GEAR_FLAPS_NEEDLE, 0, fuel_failures,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 30, 25, -6, 3,
    FLAPS_POS_RIGHT, UpdateFlaps, gear_flaps_scale, 2, 6)

// GLOBAL: P47D 0x20ec4f30
ELEMENT_HEADER* gear_flaps_needles[] = { &gear_flaps_needle.header, 0 };

// GLOBAL: P47D 0x20ec4f38
MAKE_ICON(gear_tail, BMP_GEAR_TAIL_UP, gear_flaps_needles, 0,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 0, 0,
    GEAR_POS_NOSE, UpdateGear, ICON_SWITCH_TYPE_SET_CUR_ICON, 2, 0, 0)

// GLOBAL: P47D 0x20ec4fc0
ELEMENT_HEADER* gear_tail_icons[] = { &gear_tail.header, 0 };

// GLOBAL: P47D 0x20ec4fc8
MAKE_ICON(gear_right, BMP_GEAR_RIGHT_UP, gear_tail_icons, 0,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 0, 0,
    GEAR_POS_RIGHT, UpdateGear, ICON_SWITCH_TYPE_SET_CUR_ICON, 2, 0, 0)

// GLOBAL: P47D 0x20ec5050
ELEMENT_HEADER* gear_right_icons[] = { &gear_right.header, 0 };

// GLOBAL: P47D 0x20ec5058
MAKE_ICON(gear_left, BMP_GEAR_LEFT_UP, gear_right_icons, 0,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 0, 0,
    GEAR_POS_LEFT, UpdateGear, ICON_SWITCH_TYPE_SET_CUR_ICON, 2, 0, 0)

// GLOBAL: P47D 0x20ec50e0
ELEMENT_HEADER* gear_left_icons[] = { &gear_left.header, 0 };

// GLOBAL: P47D 0x20ec50e8
MAKE_STATIC(gear_background, BMP_GEAR_BACKGROUND, gear_left_icons, 0,
    IMAGE_USE_TRANSPARENCY | IMAGE_NO_STATIC_BLENDING, 0, 0, 0)

// GLOBAL: P47D 0x20ec5144
ELEMENT_HEADER* gear_elements = &gear_background.header;

// GLOBAL: P47D 0x20ec5148
MOUSE_BEGIN(gear_mouse, HELPID_P47_FLAPS_GEAR, 0, 0)
    MOUSE_CHILD_EVENT(0, 20, 62, 62, CURSOR_HAND, MOUSE_LEFTSINGLE, KEY_GEAR_TOGGLE)
    MOUSE_CHILD_EVENT(31, 0, 31, 20, CURSOR_UPARROW, MOUSE_LEFTSINGLE, KEY_FLAPS_INCR)
    MOUSE_CHILD_EVENT(0, 0, 31, 20, CURSOR_DOWNARROW, MOUSE_LEFTSINGLE, KEY_FLAPS_DECR)
MOUSE_END
