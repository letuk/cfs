#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME tachometer_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* tachometer_elements;
extern MOUSERECT tachometer_mouse[];

// Revolutions per minute.
// GLOBAL: FW190A 0x20cb5aa8
NONLINEARITY tachometer_scale[] = {
    { { 35, 65 }, 0, 0 },
    { { 22, 59 }, 500, 0 },
    { { 9, 39 }, 1000, 0 },
    { { 20, 18 }, 1500, 0 },
    { { 41, 11 }, 2000, 0 },
    { { 60, 24 }, 2500, 0 },
    { { 62, 47 }, 3000, 0 },
    { { 44, 63 }, 3500, 0 }
};

// GLOBAL: FW190A 0x20cb5b68
char tachometer_name[] = "Tachometer\0";

// GLOBAL: FW190A 0x20cb5b78
GAUGE_HEADER(73, tachometer_name, &tachometer_elements, tachometer_mouse, 0)

// GLOBAL: FW190A 0x20cb5be8
FAILURE_RECORD tachometer_failures[] = {
    { FAIL_SYSTEM_ELECTRICAL, FAIL_ACTION_NO_DRAW },
    { FAIL_NONE, FAIL_ACTION_NONE }
};

// Original: FW190a.gau 0x20cb15d0
// FUNCTION: FW190A 0x20cb15d0
double LimitTachometerRPM(double rpm)
{
    if (rpm < 0)
        rpm = 0;
    else if (rpm > 3500)
        rpm = 3500;
    return rpm;
}

// GLOBAL: FW190A 0x20cb5c00
ELEMENT_NEEDLE tachometer_needle = {
    ELEMENT_START(ELEMENT_TYPE_NEEDLE, BMP_TACHOMETER_NEEDLE, 36, 36, 12, 4,
        0, tachometer_failures, IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0),
    { RECIP_ENGINE1_ENGINE_RPM }, 0, LimitTachometerRPM, 0, 0,
    { 40, 4 }, tachometer_scale, 8, 6
};

// GLOBAL: FW190A 0x20cb5ce8
ELEMENT_HEADER* tachometer_needles[] = { &tachometer_needle.header, 0 };

// GLOBAL: FW190A 0x20cb5cf0
MAKE_STATIC(tachometer_background, BMP_TACHOMETER_BACKGROUND, tachometer_needles, 0,
    IMAGE_USE_TRANSPARENCY, 0, 0, 0)

// GLOBAL: FW190A 0x20cb5d4c
ELEMENT_HEADER* tachometer_elements = &tachometer_background.header;

// GLOBAL: FW190A 0x20cb5d50
MOUSE_BEGIN(tachometer_mouse, HELPID_FW190A_TACHOMETER, 0, 0)
MOUSE_END
