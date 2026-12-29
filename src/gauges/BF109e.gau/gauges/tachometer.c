#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME tachometer_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* tachometer_elements;
extern MOUSERECT tachometer_mouse[];

// Revolutions per minute.
// GLOBAL: BF109E 0x20b060c0
NONLINEARITY tachometer_scale[] = {
    { { 36, 61 }, 0, 0 },
    { { 29, 61 }, 600, 0 },
    { { 16, 50 }, 1000, 0 },
    { { 12, 36 }, 1500, 0 },
    { { 32, 9 }, 2000, 0 },
    { { 57, 18 }, 2500, 0 },
    { { 62, 43 }, 3000, 0 },
    { { 47, 60 }, 3500, 0 },
    { { 43, 63 }, 3600, 0 }
};

// GLOBAL: BF109E 0x20b06198
char tachometer_name[] = "Tachometer\0";

// GLOBAL: BF109E 0x20b061a8
GAUGE_HEADER(73, tachometer_name, &tachometer_elements, tachometer_mouse, 0)

// GLOBAL: BF109E 0x20b06218
FAILURE_RECORD tachometer_failures[] = {
    { FAIL_SYSTEM_ELECTRICAL, FAIL_ACTION_NO_DRAW },
    { FAIL_NONE, FAIL_ACTION_NONE }
};

// Original: BF109e.gau 0x20b01880
// FUNCTION: BF109E 0x20b01880
double LimitTachometerRPM(double rpm)
{
    if (rpm < 0)
        rpm = 0;
    else if (rpm > 3600)
        rpm = 3600;
    return rpm;
}

// GLOBAL: BF109E 0x20b06230
ELEMENT_NEEDLE tachometer_needle = {
    ELEMENT_START(ELEMENT_TYPE_NEEDLE, BMP_TACHOMETER_NEEDLE, 36, 36, 11, 5,
        0, tachometer_failures, IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0),
    { RECIP_ENGINE1_ENGINE_RPM }, 0, LimitTachometerRPM, 0, 0,
    { 30, 0 }, tachometer_scale, 9, 6
};

// GLOBAL: BF109E 0x20b06318
ELEMENT_HEADER* tachometer_needles[] = { &tachometer_needle.header, 0 };

// GLOBAL: BF109E 0x20b06320
MAKE_STATIC(tachometer_background, BMP_TACHOMETER_BACKGROUND, tachometer_needles, 0,
    IMAGE_USE_TRANSPARENCY, 0, 0, 0)

// GLOBAL: BF109E 0x20b0637c
ELEMENT_HEADER* tachometer_elements = &tachometer_background.header;

// GLOBAL: BF109E 0x20b06380
MOUSE_BEGIN(tachometer_mouse, HELPID_BF109_TACHOMETER, 0, 0)
MOUSE_END
