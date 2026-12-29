#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME altimeter_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* altimeter_elements;
extern MOUSERECT altimeter_mouse[];

// The hands point up at zero feet.
#define ALTIMETER_NEEDLE_ANGLE 90.0

// GLOBAL: P51D 0x20fc3370
char altimeter_name[] = "Altimeter\0";

// GLOBAL: P51D 0x20fc3380
GAUGE_HEADER(67, altimeter_name, &altimeter_elements, altimeter_mouse, 0)

// GLOBAL: P51D 0x20fc33f0
FAILURE_RECORD altimeter_failures[] = {
    { FAIL_GAUGE_ALTIMETER, FAIL_ACTION_FREEZE },
    { FAIL_SYSTEM_PITOT_STATIC, FAIL_ACTION_FREEZE },
    { FAIL_NONE, FAIL_ACTION_NONE }
};

// Original: P51d.gau 0x20fc1060
// FUNCTION: P51D 0x20fc1060
double UpdateAltimeterHundreds(ELEMENT_NEEDLE* needle)
{
    return needle->source_var.var_value.n * (360.0 * 0.001) - ALTIMETER_NEEDLE_ANGLE;
}

// Original: P51d.gau 0x20fc1080
// FUNCTION: P51D 0x20fc1080
double UpdateAltimeterThousands(ELEMENT_NEEDLE* needle)
{
    return needle->source_var.var_value.n * (360.0 * 0.0001) - ALTIMETER_NEEDLE_ANGLE;
}

// Original: P51d.gau 0x20fc10a0
// FUNCTION: P51D 0x20fc10a0
double UpdateAltimeterTenThousands(ELEMENT_NEEDLE* needle)
{
    return needle->source_var.var_value.n * (360.0 * 0.00001) - ALTIMETER_NEEDLE_ANGLE;
}

// GLOBAL: P51D 0x20fc3418
MAKE_NEEDLE(altimeter_ten_thousands_needle, BMP_ALTIMETER_TEN_THOUSANDS_NEEDLE, 0, altimeter_failures,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 33, 33, 2, 2,
    ALT_FROM_BAROMETRIC_PRESSURE, UpdateAltimeterTenThousands, 0, 0, 12)

// GLOBAL: P51D 0x20fc3500
ELEMENT_HEADER* altimeter_ten_thousands_needles[] = { &altimeter_ten_thousands_needle.header, 0 };

// GLOBAL: P51D 0x20fc3508
MAKE_NEEDLE(altimeter_thousands_needle, BMP_ALTIMETER_THOUSANDS_NEEDLE, altimeter_ten_thousands_needles,
    altimeter_failures, IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 33, 33, 6, 4,
    ALT_FROM_BAROMETRIC_PRESSURE, UpdateAltimeterThousands, 0, 0, 12)

// GLOBAL: P51D 0x20fc35f0
ELEMENT_HEADER* altimeter_thousands_needles[] = { &altimeter_thousands_needle.header, 0 };

// GLOBAL: P51D 0x20fc35f8
MAKE_NEEDLE(altimeter_hundreds_needle, BMP_ALTIMETER_HUNDREDS_NEEDLE, altimeter_thousands_needles,
    altimeter_failures, IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 33, 33, 12, 2,
    ALT_FROM_BAROMETRIC_PRESSURE, UpdateAltimeterHundreds, 0, 0, 12)

// GLOBAL: P51D 0x20fc36e0
ELEMENT_HEADER* altimeter_hundreds_needles[] = { &altimeter_hundreds_needle.header, 0 };

// GLOBAL: P51D 0x20fc36e8
MAKE_STATIC(altimeter_background, BMP_ALTIMETER_BACKGROUND, altimeter_hundreds_needles, altimeter_failures,
    IMAGE_USE_TRANSPARENCY, 0, 0, 0)

// GLOBAL: P51D 0x20fc3744
ELEMENT_HEADER* altimeter_elements = &altimeter_background.header;

// GLOBAL: P51D 0x20fc3748
MOUSE_BEGIN(altimeter_mouse, HELPID_P51_ALTIMETER, 0, 0)
    MOUSE_PARENT_BEGIN(2, 54, 22, 74, HELP_NONE)
        MOUSE_CHILD_EVENT(0, 0, 20, 10, CURSOR_DOWNARROW,
            MOUSE_LEFTSINGLE | MOUSE_DOWN_REPEAT, KEY_KOHLSMAN_DEC)
        MOUSE_CHILD_EVENT(0, 10, 20, 20, CURSOR_UPARROW,
            MOUSE_LEFTSINGLE | MOUSE_DOWN_REPEAT, KEY_KOHLSMAN_INC)
    MOUSE_PARENT_END
MOUSE_END
