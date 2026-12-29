#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME altimeter_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* altimeter_elements;
extern MOUSERECT altimeter_mouse[];

// GLOBAL: P47D 0x20ec3388
char altimeter_name[] = "Altimeter\0";

// GLOBAL: P47D 0x20ec3398
GAUGE_HEADER(75, altimeter_name, &altimeter_elements, altimeter_mouse, 0)

// GLOBAL: P47D 0x20ec3408
FAILURE_RECORD altimeter_failures[] = {
    { FAIL_GAUGE_ALTIMETER, FAIL_ACTION_FREEZE },
    { FAIL_SYSTEM_PITOT_STATIC, FAIL_ACTION_FREEZE },
    { FAIL_NONE, FAIL_ACTION_NONE }
};

// Each needle makes one turn per 1,000, 10,000 or 100,000 feet.
// Original: P47d.gau 0x20ec1060
// FUNCTION: P47D 0x20ec1060
double UpdateAltimeterHundreds(ELEMENT_NEEDLE* needle)
{
    return needle->source_var.var_value.n * (360.0 * 0.001) - 90.0;
}

// Original: P47d.gau 0x20ec1080
// FUNCTION: P47D 0x20ec1080
double UpdateAltimeterThousands(ELEMENT_NEEDLE* needle)
{
    return needle->source_var.var_value.n * (360.0 * 0.0001) - 90.0;
}

// Original: P47d.gau 0x20ec10a0
// FUNCTION: P47D 0x20ec10a0
double UpdateAltimeterTenThousands(ELEMENT_NEEDLE* needle)
{
    return needle->source_var.var_value.n * (360.0 * 0.00001) - 90.0;
}

// GLOBAL: P47D 0x20ec3430
MAKE_NEEDLE(altimeter_ten_thousands_needle, BMP_ALTIMETER_TEN_THOUSANDS_NEEDLE, 0, altimeter_failures,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 37, 37, 3, 5,
    ALT_FROM_BAROMETRIC_PRESSURE, UpdateAltimeterTenThousands, 0, 0, 12)

// GLOBAL: P47D 0x20ec3518
ELEMENT_HEADER* altimeter_ten_thousands_needles[] = { &altimeter_ten_thousands_needle.header, 0 };

// GLOBAL: P47D 0x20ec3520
MAKE_NEEDLE(altimeter_thousands_needle, BMP_ALTIMETER_THOUSANDS_NEEDLE, altimeter_ten_thousands_needles, altimeter_failures,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 37, 37, 8, 4,
    ALT_FROM_BAROMETRIC_PRESSURE, UpdateAltimeterThousands, 0, 0, 12)

// GLOBAL: P47D 0x20ec3608
ELEMENT_HEADER* altimeter_thousands_needles[] = { &altimeter_thousands_needle.header, 0 };

// GLOBAL: P47D 0x20ec3610
MAKE_NEEDLE(altimeter_hundreds_needle, BMP_ALTIMETER_HUNDREDS_NEEDLE, altimeter_thousands_needles, altimeter_failures,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 37, 37, 9, 3,
    ALT_FROM_BAROMETRIC_PRESSURE, UpdateAltimeterHundreds, 0, 0, 12)

// GLOBAL: P47D 0x20ec36f8
ELEMENT_HEADER* altimeter_hundreds_needles[] = { &altimeter_hundreds_needle.header, 0 };

// GLOBAL: P47D 0x20ec3700
MAKE_STATIC(altimeter_background, BMP_ALTIMETER_BACKGROUND, altimeter_hundreds_needles, altimeter_failures,
    IMAGE_USE_TRANSPARENCY, 0, 0, 0)

// GLOBAL: P47D 0x20ec375c
ELEMENT_HEADER* altimeter_elements = &altimeter_background.header;

// GLOBAL: P47D 0x20ec3760
MOUSE_BEGIN(altimeter_mouse, HELPID_P47_ALTIMETER, 0, 0)
    MOUSE_PARENT_BEGIN(2, 60, 17, 75, HELP_NONE)
        MOUSE_CHILD_EVENT(0, 0, 15, 7, CURSOR_DOWNARROW,
            MOUSE_LEFTSINGLE | MOUSE_DOWN_REPEAT, KEY_KOHLSMAN_DEC)
        MOUSE_CHILD_EVENT(0, 7, 15, 15, CURSOR_UPARROW,
            MOUSE_LEFTSINGLE | MOUSE_DOWN_REPEAT, KEY_KOHLSMAN_INC)
    MOUSE_PARENT_END
MOUSE_END
