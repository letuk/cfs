#include <math.h>
#include "module/linkage.h"
#include "coordinates/coordinate_text.h"

#define IDS_HEMISPHERE_LETTERS 0x9100

// GLOBAL: NUMERIC 0x20a27198
char g_decimalPoint = '.';
// GLOBAL: NUMERIC 0x20a2719c
int g_fractionalMinutes = 1;
// GLOBAL: NUMERIC 0x20a271a0
unsigned long g_minuteDigits = 2;
// GLOBAL: NUMERIC 0x20a271a8
double g_minuteScale = 100.0;

// GLOBAL: NUMERIC 0x20a271fc
char g_northLetter;
// GLOBAL: NUMERIC 0x20a27320
char g_southLetter;
// GLOBAL: NUMERIC 0x20a271fd
char g_eastLetter;
// GLOBAL: NUMERIC 0x20a27204
char g_westLetter;

// Reads the four hemisphere letters and the preferences for coordinate texts.
// Original: NUMERIC.DLL 0x20a25620
// FUNCTION: NUMERIC 0x20a25620
void ModuleInit(void)
{
    char letters[10];

    ImportTable.api.link->resource_string_get(IDS_HEMISPHERE_LETTERS, letters, sizeof(letters));
    g_northLetter = letters[0];
    g_southLetter = letters[2];
    g_eastLetter = letters[4];
    g_westLetter = letters[6];

    ImportTable.api.link->configuration_int_get("MAIN", "DISPLAY_FRACTIONAL_MINUTES", (unsigned long*)&g_fractionalMinutes);
    ImportTable.api.link->configuration_int_get("MAIN", "FRACTIONAL_MINUTE_DIGITS", &g_minuteDigits);
    if (g_minuteDigits == 0)
        g_minuteDigits = 1;
    if (g_minuteDigits > 4)
        g_minuteDigits = 4;
    g_minuteScale = pow(10.0, g_minuteDigits);
}

// Original: NUMERIC.DLL 0x20a256e0
// FUNCTION: NUMERIC 0x20a256e0
void ModuleDeinit(void)
{
}
