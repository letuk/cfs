#include "aircraft/model_colors.h"
#include "aircraft/aircraft.h"
#include "module/imports.h"

typedef struct ColorName {
    char* name;
    unsigned color;
} ColorName;

// Sorted for FindColor.
// GLOBAL: ACONTAIN 0x20604010
const ColorName g_colorNames[] = {
    { "BLACK", 0xf000 },
    { "BLUE", 0xf007 },
    { "BRICK", 0xf00c },
    { "BRIGHT_AQUA", 0xf012 },
    { "BRIGHT_BLUE", 0xf011 },
    { "BRIGHT_DKGRAY", 0xf032 },
    { "BRIGHT_GRAY", 0xf033 },
    { "BRIGHT_GREEN", 0xf010 },
    { "BRIGHT_LTGRAY", 0xf034 },
    { "BRIGHT_ORANGE", 0xf013 },
    { "BRIGHT_RED", 0xf00f },
    { "BRIGHT_WHITE", 0xf015 },
    { "BRIGHT_YELLOW", 0xf014 },
    { "BROWN", 0xf00a },
    { "CONST_WHITE", 0xf016 },
    { "DARK_BLUE", 0xf019 },
    { "DARK_BRICK", 0xf01e },
    { "DARK_BROWN", 0xf01c },
    { "DARK_GREEN", 0xf018 },
    { "DARK_OLIVE", 0xf01f },
    { "DARK_ORANGE", 0xf01a },
    { "DARK_RED", 0xf017 },
    { "DARK_TAN", 0xf01d },
    { "DARK_YELLOW", 0xf01b },
    { "DKGRAY", 0xf001 },
    { "GRAY", 0xf002 },
    { "GREEN", 0xf006 },
    { "LIGHT_BLUE", 0xf02b },
    { "LIGHT_BRICK", 0xf030 },
    { "LIGHT_BROWN", 0xf02e },
    { "LIGHT_GREEN", 0xf02a },
    { "LIGHT_OLIVE", 0xf031 },
    { "LIGHT_ORANGE", 0xf02c },
    { "LIGHT_RED", 0xf029 },
    { "LIGHT_TAN", 0xf02f },
    { "LIGHT_YELLOW", 0xf02d },
    { "LTGRAY", 0xf003 },
    { "MED_BLUE", 0xf022 },
    { "MED_BRICK", 0xf027 },
    { "MED_BROWN", 0xf025 },
    { "MED_GREEN", 0xf021 },
    { "MED_OLIVE", 0xf028 },
    { "MED_ORANGE", 0xf023 },
    { "MED_RED", 0xf020 },
    { "MED_TAN", 0xf026 },
    { "MED_YELLOW", 0xf024 },
    { "OLIVE", 0xf00d },
    { "ORANGE", 0xf008 },
    { "RED", 0xf005 },
    { "TAN", 0xf00b },
    { "WATER", 0xf00e },
    { "WHITE", 0xf004 },
    { "YELLOW", 0xf009 },
};

// Original: ACONTAIN.DLL 0x206030b0
// FUNCTION: ACONTAIN 0x206030b0
int LoadColors(AIRCRAFT_CONTAINER* aircraft)
{
    char key[4];
    char value[0x20];
    char config[0x104];
    int i;

    if (!GetAircraftEntry(aircraft, ENTRY_MODEL_CONFIG, config, sizeof(config)))
        return FALSE;
    for (i = 0; i < MODEL_COLOR_COUNT; ++i) {
        wsprintf(key, "%.2d", i);
        value[0] = '\0';
        ImportTable.api.link->configuration_string_get_private("colors", key, value, sizeof(value), config, TYPE_CONFIG);
        aircraft->visual_model_params->colors[i] = FindColor(value);
    }
    return TRUE;
}

// Original: ACONTAIN.DLL 0x20603160
// FUNCTION: ACONTAIN 0x20603160
unsigned short FindColor(char* name)
{
    int i;
    int order;

    if (name && *name) {
        for (i = 0; i < sizeof(g_colorNames) / sizeof(g_colorNames[0]); ++i) {
            order = ImportTable.api.link->string_compare_ignore_case(name, g_colorNames[i].name);
            if (order == -1)
                break;
            if (order == 0)
                return (unsigned short)g_colorNames[i].color;
        }
    }
    return 0;
}
