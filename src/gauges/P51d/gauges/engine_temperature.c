#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME engine_temperature_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* engine_temperature_elements;
extern MOUSERECT engine_temperature_mouse[];

// GLOBAL: P51D 0x20fc42b0
NONLINEARITY engine_temperature_scale[] = {
    { { 9, 24 }, -500, 0 },
    { { 16, 3 }, 0, 0 },
    { { 26, 12 }, 500, 0 },
    { { 35, 16 }, 1000, 0 },
    { { 42, 23 }, 1500, 0 }
};

// GLOBAL: P51D 0x20fc4328
char engine_temperature_name[] = "Engine_Temperature\0";

// GLOBAL: P51D 0x20fc4340
GAUGE_HEADER(53, engine_temperature_name, &engine_temperature_elements, engine_temperature_mouse, 0)

// Original: P51d.gau 0x20fc1250
// FUNCTION: P51D 0x20fc1250
double UpdateEngineTemperature(ELEMENT_NEEDLE* needle)
{
    // Rankine to Celsius.
    double temperature = (needle->source_var.var_value.n - 459.7 - 32.0) * 0.55556;

    if (temperature > 1500)
        temperature = 1500;
    if (temperature < -500)
        temperature = -500;
    return temperature;
}

// GLOBAL: P51D 0x20fc43b0
MAKE_NEEDLE(engine_temperature_needle, BMP_ENGINE_TEMPERATURE_NEEDLE, 0, 0,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 26, 33, -5, 3,
    RECIP_ENGINE1_CHT_DEGR, UpdateEngineTemperature, engine_temperature_scale, 5, 6)

// GLOBAL: P51D 0x20fc4498
ELEMENT_HEADER* engine_temperature_needles[] = { &engine_temperature_needle.header, 0 };

// GLOBAL: P51D 0x20fc44a0
MAKE_STATIC(engine_temperature_background, BMP_ENGINE_TEMPERATURE_BACKGROUND,
    engine_temperature_needles, 0, IMAGE_USE_TRANSPARENCY, 0, 0, 0)

// GLOBAL: P51D 0x20fc44fc
ELEMENT_HEADER* engine_temperature_elements = &engine_temperature_background.header;

// GLOBAL: P51D 0x20fc4500
MOUSE_BEGIN(engine_temperature_mouse, HELPID_P51_ENGINE_TEMP, 0, 0)
MOUSE_END
