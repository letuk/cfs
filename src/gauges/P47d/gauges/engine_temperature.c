#undef GAUGEHDR_VAR_NAME
#define GAUGEHDR_VAR_NAME engine_temperature_gauge

extern GAUGEHDR GAUGEHDR_VAR_NAME;
extern ELEMENT_HEADER* engine_temperature_elements;
extern MOUSERECT engine_temperature_mouse[];

// Degrees Celsius.
// GLOBAL: P47D 0x20ec42c8
NONLINEARITY engine_temperature_scale[] = {
    { { 9, 29 }, 0, 0 },
    { { 18, 21 }, 100, 0 },
    { { 30, 20 }, 200, 0 },
    { { 43, 24 }, 300, 0 },
    { { 47, 29 }, 350, 0 }
};

// GLOBAL: P47D 0x20ec4340
char engine_temperature_name[] = "Engine_Temperature\0";

// GLOBAL: P47D 0x20ec4358
GAUGE_HEADER(58, engine_temperature_name, &engine_temperature_elements, engine_temperature_mouse, 0)

// Original: P47d.gau 0x20ec1250
// FUNCTION: P47D 0x20ec1250
double UpdateEngineTemperature(ELEMENT_NEEDLE* needle)
{
    // Cylinder head temperature in Rankine to Celsius.
    double temperature = (needle->source_var.var_value.n - 459.7 - 32.0) * 0.55556;

    if (temperature > 350)
        temperature = 350;
    if (temperature < 0)
        temperature = 0;
    return temperature;
}

// GLOBAL: P47D 0x20ec43c8
MAKE_NEEDLE(engine_temperature_needle, BMP_ENGINE_TEMPERATURE_NEEDLE, 0, 0,
    IMAGE_USE_ERASE | IMAGE_USE_TRANSPARENCY, 0, 28, 42, -9, 3,
    RECIP_ENGINE1_CHT_DEGR, UpdateEngineTemperature, engine_temperature_scale, 5, 6)

// GLOBAL: P47D 0x20ec44b0
ELEMENT_HEADER* engine_temperature_needles[] = { &engine_temperature_needle.header, 0 };

// GLOBAL: P47D 0x20ec44b8
MAKE_STATIC(engine_temperature_background, BMP_ENGINE_TEMPERATURE_BACKGROUND, engine_temperature_needles, 0,
    IMAGE_USE_TRANSPARENCY, 0, 0, 0)

// GLOBAL: P47D 0x20ec4514
ELEMENT_HEADER* engine_temperature_elements = &engine_temperature_background.header;

// GLOBAL: P47D 0x20ec4518
MOUSE_BEGIN(engine_temperature_mouse, HELPID_P47_ENGINE_TEMP, 0, 0)
MOUSE_END
