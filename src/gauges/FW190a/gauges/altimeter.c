#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME altimeter_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* altimeter_elements;
extern MOUSERECT altimeter_mouse[];

// Angle of the needle image. Retail subtracts it.
#define ALTIMETER_NEEDLE_ANGLE (-90.0)

// GLOBAL: FW190A 0x20cb3370
char altimeter_name[] = "Altimeter\0";

// GLOBAL: FW190A 0x20cb3380
GAUGE_HEADER(73, altimeter_name, &altimeter_elements, altimeter_mouse, 0)

// GLOBAL: FW190A 0x20cb33f0
FAILURE_RECORD altimeter_failures[] = {
    { FAIL_GAUGE_ALTIMETER, FAIL_ACTION_FREEZE },
    { FAIL_SYSTEM_PITOT_STATIC, FAIL_ACTION_FREEZE },
    { FAIL_NONE, FAIL_ACTION_NONE }
};

// Original: FW190a.gau 0x20cb1070
// FUNCTION: FW190A 0x20cb1070
double UpdateAltimeterNeedle(ELEMENT_NEEDLE* needle)
{
    double meters = needle->source_var.var_value.n * (1 / 3.28);

    return meters * 0.36 - ALTIMETER_NEEDLE_ANGLE;
}

// GLOBAL: FW190A 0x20cb3418
MAKE_NEEDLE(altimeter_needle, BMP_ALTIMETER_NEEDLE, 0, altimeter_failures,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 36, 36, 10, 6,
    ALT_FROM_BAROMETRIC_PRESSURE, UpdateAltimeterNeedle, 0, 0, 12)

// GLOBAL: FW190A 0x20cb3500
ELEMENT_HEADER* altimeter_needles[] = { &altimeter_needle.header, 0 };

// Original: FW190a.gau 0x20cb1090
// FUNCTION: FW190A 0x20cb1090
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

// GLOBAL: FW190A 0x20cb3508
MAKE_MOVING(altimeter_scale, BMP_ALTIMETER_SCALE, altimeter_needles, altimeter_failures,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 29, 49,
    ALT_FROM_BAROMETRIC_PRESSURE, UpdateAltimeterScale, 0, 30, MODULE_VAR_NONE, 0, 0, 0)

// GLOBAL: FW190A 0x20cb3608
ELEMENT_HEADER* altimeter_scales[] = { &altimeter_scale.header, 0 };

// GLOBAL: FW190A 0x20cb3610
MAKE_STATIC(altimeter_background, BMP_ALTIMETER_BACKGROUND, altimeter_scales, altimeter_failures,
    IMAGE_USE_TRANSPARENCY, 0, 0, 0)

// GLOBAL: FW190A 0x20cb366c
ELEMENT_HEADER* altimeter_elements = &altimeter_background.header;

// GLOBAL: FW190A 0x20cb3670
MOUSE_BEGIN(altimeter_mouse, HELPID_FW190A_ALTIMETER, 0, 0)
    MOUSE_PARENT_BEGIN(22, 62, 42, 82, HELP_NONE)
        MOUSE_CHILD_EVENT(0, 0, 10, 20, CURSOR_DOWNARROW,
            MOUSE_LEFTSINGLE | MOUSE_DOWN_REPEAT, KEY_KOHLSMAN_DEC)
        MOUSE_CHILD_EVENT(0, 10, 20, 20, CURSOR_UPARROW,
            MOUSE_LEFTSINGLE | MOUSE_DOWN_REPEAT, KEY_KOHLSMAN_INC)
    MOUSE_PARENT_END
MOUSE_END
