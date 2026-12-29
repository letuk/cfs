#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME tachometer_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* tachometer_elements;
extern MOUSERECT tachometer_mouse[];

// Revolutions per minute.
// GLOBAL: P47D 0x20ec5eb8
NONLINEARITY tachometer_scale[] = {
    { { 27, 57 }, 0, 0 },
    { { 39, 57 }, 4500, 0 }
};

// GLOBAL: P47D 0x20ec5ee8
char tachometer_name[] = "Tachometer\0";

// GLOBAL: P47D 0x20ec5ef8
GAUGE_HEADER(67, tachometer_name, &tachometer_elements, tachometer_mouse, 0)

// GLOBAL: P47D 0x20ec5f68
FAILURE_RECORD tachometer_failures[] = {
    { FAIL_SYSTEM_ELECTRICAL, FAIL_ACTION_NO_DRAW },
    { FAIL_NONE, FAIL_ACTION_NONE }
};

// Original: P47d.gau 0x20ec1870
// FUNCTION: P47D 0x20ec1870
double LimitTachometerRPM(double rpm)
{
    if (rpm < 0)
        rpm = 0;
    else if (rpm > 4500)
        rpm = 4500;
    return rpm;
}

// GLOBAL: P47D 0x20ec5f80
ELEMENT_NEEDLE tachometer_needle = {
    ELEMENT_START(ELEMENT_TYPE_NEEDLE, BMP_TACHOMETER_NEEDLE, 34, 34, 11, 3,
        0, tachometer_failures, IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0),
    { RECIP_ENGINE1_ENGINE_RPM }, 0, LimitTachometerRPM, 0, 0,
    { 30, 3 }, tachometer_scale, 2, 6
};

// GLOBAL: P47D 0x20ec6068
ELEMENT_HEADER* tachometer_needles[] = { &tachometer_needle.header, 0 };

// GLOBAL: P47D 0x20ec6070
MAKE_STATIC(tachometer_background, BMP_TACHOMETER_BACKGROUND, tachometer_needles, 0,
    IMAGE_USE_TRANSPARENCY, 0, 0, 0)

// GLOBAL: P47D 0x20ec60cc
ELEMENT_HEADER* tachometer_elements = &tachometer_background.header;

// GLOBAL: P47D 0x20ec60d0
MOUSE_BEGIN(tachometer_mouse, HELPID_P47_TACHOMETER, 0, 0)
MOUSE_END
