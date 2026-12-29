#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME engine_temperature_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* engine_temperature_elements;
extern MOUSERECT engine_temperature_mouse[];

// GLOBAL: BF109E 0x20b042c0
NONLINEARITY engine_temperature_scale[] = {
    { { 9, 24 }, 40, 0 },
    { { 34, 16 }, 100, 0 },
    { { 45, 22 }, 140, 0 }
};

// GLOBAL: BF109E 0x20b04308
char engine_temperature_name[] = "Engine_Temperature\0";

// GLOBAL: BF109E 0x20b04320
GAUGE_HEADER(54, engine_temperature_name, &engine_temperature_elements, engine_temperature_mouse, 0)

// Original: BF109e.gau 0x20b012b0
// FUNCTION: BF109E 0x20b012b0
double UpdateEngineTemperature(ELEMENT_NEEDLE* needle)
{
    // Rankine to Celsius.
    double temperature = (needle->source_var.var_value.n - 459.7 - 32.0) * 0.55556;

    if (temperature > 140)
        temperature = 140;
    if (temperature < 40)
        temperature = 40;
    return temperature;
}

// GLOBAL: BF109E 0x20b04390
MAKE_NEEDLE(engine_temperature_needle, BMP_ENGINE_TEMPERATURE_NEEDLE, 0, 0,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 26, 32, 2, 2,
    RECIP_ENGINE1_RADIATOR_DEGR, UpdateEngineTemperature, engine_temperature_scale, 3, 6)

// GLOBAL: BF109E 0x20b04478
ELEMENT_HEADER* engine_temperature_needles[] = { &engine_temperature_needle.header, 0 };

// GLOBAL: BF109E 0x20b04480
MAKE_STATIC(engine_temperature_background, BMP_ENGINE_TEMPERATURE_BACKGROUND,
    engine_temperature_needles, 0, IMAGE_USE_TRANSPARENCY, 0, 0, 0)

// GLOBAL: BF109E 0x20b044dc
ELEMENT_HEADER* engine_temperature_elements = &engine_temperature_background.header;

// GLOBAL: BF109E 0x20b044e0
MOUSE_BEGIN(engine_temperature_mouse, HELPID_BF109_ENGINE_TEMP, 0, 0)
MOUSE_END
