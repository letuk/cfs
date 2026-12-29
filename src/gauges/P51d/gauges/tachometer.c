#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME tachometer_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* tachometer_elements;
extern MOUSERECT tachometer_mouse[];

// Revolutions per minute.
// GLOBAL: P51D 0x20fc5b98
NONLINEARITY tachometer_scale[] = {
    { { 26, 55 }, 0, 0 },
    { { 38, 56 }, 4500, 0 }
};

// GLOBAL: P51D 0x20fc5bc8
char tachometer_name[] = "Tachometer\0";

// GLOBAL: P51D 0x20fc5bd8
GAUGE_HEADER(65, tachometer_name, &tachometer_elements, tachometer_mouse, 0)

// GLOBAL: P51D 0x20fc5c48
FAILURE_RECORD tachometer_failures[] = {
    { FAIL_SYSTEM_ELECTRICAL, FAIL_ACTION_NO_DRAW },
    { FAIL_NONE, FAIL_ACTION_NONE }
};

// Original: P51d.gau 0x20fc1830
// FUNCTION: P51D 0x20fc1830
double LimitTachometerRPM(double rpm)
{
    if (rpm < 0)
        rpm = 0;
    else if (rpm > 4500)
        rpm = 4500;
    return rpm;
}

// GLOBAL: P51D 0x20fc5c60
ELEMENT_NEEDLE tachometer_needle = {
    ELEMENT_START(ELEMENT_TYPE_NEEDLE, BMP_TACHOMETER_NEEDLE, 32, 32, 11, 3,
        0, tachometer_failures, IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0),
    { RECIP_ENGINE1_ENGINE_RPM }, 0, LimitTachometerRPM, 0, 0,
    { 30, 3 }, tachometer_scale, 2, 6
};

// GLOBAL: P51D 0x20fc5d48
ELEMENT_HEADER* tachometer_needles[] = { &tachometer_needle.header, 0 };

// GLOBAL: P51D 0x20fc5d50
MAKE_STATIC(tachometer_background, BMP_TACHOMETER_BACKGROUND, tachometer_needles, 0,
    IMAGE_USE_TRANSPARENCY, 0, 0, 0)

// GLOBAL: P51D 0x20fc5dac
ELEMENT_HEADER* tachometer_elements = &tachometer_background.header;

// GLOBAL: P51D 0x20fc5db0
MOUSE_BEGIN(tachometer_mouse, HELPID_P51_TACHOMETER, 0, 0)
MOUSE_END
