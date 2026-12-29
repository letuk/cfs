#include "debug/console.h"
#include "module/imports.h"

// GLOBAL: ADVDRV 0x2061b1e0
unsigned g_errorTexts[] = { 0x2331, 0x2332, 0x2333, 0x2334, 0x2335, 0x2336, 0x2337, 0x2338 };

// GLOBAL: ADVDRV 0x2061ba28
HANDLE g_console = NULL;

// Original: ADVDRV.DLL 0x20615b60
// FUNCTION: ADVDRV 0x20615b60
void PrintText(char* text)
{
    DWORD written;

    WriteFile(g_console, text, ImportTable.api.link->string_length(text), &written, NULL);
}

// Original: ADVDRV.DLL 0x20615b90
// FUNCTION: ADVDRV 0x20615b90
void ReportError(unsigned error)
{
    char text[0x400];

    if (error < sizeof(g_errorTexts) / sizeof(g_errorTexts[0])) {
        ImportTable.api.link->resource_string_get(g_errorTexts[error], text, sizeof(text));
        ImportTable.api.link->string_concatenate(text, "\n");
        PrintText(text);
    }
}
