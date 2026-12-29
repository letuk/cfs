#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME altimeter_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* altimeter_elements;
extern MOUSERECT altimeter_mouse[];

// Angle of the needle image. Retail subtracts it.
#define ALTIMETER_NEEDLE_ANGLE (-90.0)

// GLOBAL: BF109E 0x20b03358
char altimeter_name[] = "Altimeter\0";

// GLOBAL: BF109E 0x20b03368
GAUGE_HEADER(71, altimeter_name, &altimeter_elements, altimeter_mouse, 0)

// GLOBAL: BF109E 0x20b033d8
FAILURE_RECORD altimeter_failures[] = {
    { FAIL_GAUGE_ALTIMETER, FAIL_ACTION_FREEZE },
    { FAIL_SYSTEM_PITOT_STATIC, FAIL_ACTION_FREEZE },
    { FAIL_NONE, FAIL_ACTION_NONE }
};

// Original: BF109e.gau 0x20b01070
// FUNCTION: BF109E 0x20b01070
double UpdateAltimeterNeedle(ELEMENT_NEEDLE* needle)
{
    double meters = needle->source_var.var_value.n * (1 / 3.28);

    return meters * 0.36 - ALTIMETER_NEEDLE_ANGLE;
}

// GLOBAL: BF109E 0x20b03400
MAKE_NEEDLE(altimeter_needle, BMP_ALTIMETER_NEEDLE, 0, altimeter_failures,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 35, 35, 10, 6,
    ALT_FROM_BAROMETRIC_PRESSURE, UpdateAltimeterNeedle, 0, 0, 12)

// GLOBAL: BF109E 0x20b034e8
ELEMENT_HEADER* altimeter_needles[] = { &altimeter_needle.header, 0 };

// Original: BF109e.gau 0x20b01090
// FUNCTION: BF109E 0x20b01090
double UpdateAltimeterScale(ELEMENT_MOVING_IMAGE* scale)
{
    double kilometers = scale->source_var_x.var_value.n;

    kilometers *= 1 / 3.28;
    kilometers *= 0.001;

    if (kilometers < 0)
        kilometers = 0;
    else if (kilometers > 30)
        kilometers = 30;
    return kilometers;
}

// GLOBAL: BF109E 0x20b034f0
MAKE_MOVING(altimeter_scale, BMP_ALTIMETER_SCALE, altimeter_needles, altimeter_failures,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 28, 48,
    ALT_FROM_BAROMETRIC_PRESSURE, UpdateAltimeterScale, 0, 30, MODULE_VAR_NONE, 0, 0, 0)

// GLOBAL: BF109E 0x20b035f0
ELEMENT_HEADER* altimeter_scales[] = { &altimeter_scale.header, 0 };

// GLOBAL: BF109E 0x20b035f8
MAKE_STATIC(altimeter_background, BMP_ALTIMETER_BACKGROUND, altimeter_scales, altimeter_failures,
    IMAGE_USE_TRANSPARENCY, 0, 0, 0)

// GLOBAL: BF109E 0x20b03654
ELEMENT_HEADER* altimeter_elements = &altimeter_background.header;

// GLOBAL: BF109E 0x20b03658
MOUSE_BEGIN(altimeter_mouse, HELPID_BF109_ALTIMETER, 0, 0)
    MOUSE_PARENT_BEGIN(22, 62, 42, 82, HELP_NONE)
        MOUSE_CHILD_EVENT(0, 0, 10, 20, CURSOR_DOWNARROW,
            MOUSE_LEFTSINGLE | MOUSE_DOWN_REPEAT, KEY_KOHLSMAN_DEC)
        MOUSE_CHILD_EVENT(0, 10, 20, 20, CURSOR_UPARROW,
            MOUSE_LEFTSINGLE | MOUSE_DOWN_REPEAT, KEY_KOHLSMAN_INC)
    MOUSE_PARENT_END
MOUSE_END
