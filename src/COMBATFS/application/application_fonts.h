#ifndef COMBATFS_APPLICATION_FONTS_H
#define COMBATFS_APPLICATION_FONTS_H

#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif

// Font selectors accepted by app_get_font (names inferred from behavior).
typedef enum ApplicationFont
{
    APPLICATION_FONT_SMALL = 0,         // "Small Fonts", scaled to the client width
    APPLICATION_FONT_SYSTEM = 1,        // SYSTEM_FIXED_FONT stock object
    APPLICATION_FONT_TEXT = 2,          // resource string 0x10, scaled
    APPLICATION_FONT_TITLE = 3,         // resource string 0x11, scaled
    APPLICATION_FONT_TEXT_UNSCALED = 4, // resource string 0x10 at 100%
    APPLICATION_FONT_TITLE_UNSCALED = 5 // resource string 0x11 at 100%
} ApplicationFont;

ULONG ParseFontSpecification(char* face, int* height, int* charset, int* weight);
ULONG GetApplicationFont(ULONG font, HGDIOBJ* result);

#ifdef __cplusplus
}
#endif

#endif
