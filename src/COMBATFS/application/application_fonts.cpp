#include "application_fonts.h"
#include "ui/app_window_internal.h"
#include "resources/resources.h"
#include <stdlib.h>

// Scale in thousandths that the cached fonts were created with.
// GLOBAL: COMBATFS 0x0041efcc
int g_fontScale = 0;
// GLOBAL: COMBATFS 0x0041efd0
HFONT g_smallFont = NULL;
// GLOBAL: COMBATFS 0x0041efd4
HFONT g_textFont = NULL;
// GLOBAL: COMBATFS 0x0041efd8
HFONT g_titleFont = NULL;

// Splits a "face,height,charset,weight" resource string in place. The face
// keeps the leading field; missing fields keep their defaults.
// Original: COMBATFS.EXE 0x004183e0
// FUNCTION: COMBATFS 0x004183e0
ULONG ParseFontSpecification(char* face, int* height, int* charset, int* weight)
{
    *height = -11;
    *charset = DEFAULT_CHARSET;
    *weight = FW_NORMAL;

    char* heightText = face;
    while (*heightText && *heightText != ',') heightText = CharNextA(heightText);
    if (*heightText == ',') {
        *heightText++ = '\0';
        char* charsetText = heightText;
        while (*charsetText && *charsetText != ',') charsetText = CharNextA(charsetText);
        if (*charsetText == ',') {
            *charsetText++ = '\0';
            char* weightText = charsetText;
            // Retail defect preserved: the scan restarts from the field start
            // on every step, so it only terminates for one-character fields.
            while (*weightText && *weightText != ',') weightText = CharNextA(charsetText);
            if (*weightText == ',') {
                *weightText++ = '\0';
                *weight = atoi(weightText);
            }
            *charset = atoi(charsetText);
        }
        *height = atoi(heightText);
    }
    return 0;
}

// Original: COMBATFS.EXE 0x004184a0
// FUNCTION: COMBATFS 0x004184a0
ULONG GetApplicationFont(ULONG font, HGDIOBJ* result)
{
    ULONG status = 0;
    int height;
    int charset;
    int weight;
    int scale;
    HGDIOBJ object;
    char face[256];

    if (font == APPLICATION_FONT_TITLE_UNSCALED) {
        scale = 1000;
        font = APPLICATION_FONT_TITLE;
    } else if (font == APPLICATION_FONT_TEXT_UNSCALED) {
        scale = 1000;
        font = APPLICATION_FONT_TEXT;
    } else {
        scale = g_appWindowClientRect.right - g_appWindowClientRect.left;
        if (scale >= 1200) scale = 2000;
        else if (scale >= 1024) scale = 1500;
        else scale = scale < 640 ? 860 : 1000;
    }

    if (scale != g_fontScale) {
        g_fontScale = scale;
        if (g_smallFont) DeleteObject(g_smallFont);
        g_smallFont = NULL;
        if (g_textFont) DeleteObject(g_textFont);
        g_textFont = NULL;
        if (g_titleFont) DeleteObject(g_titleFont);
        g_titleFont = NULL;
    }

    face[0] = '\0';
    switch (font) {
    case APPLICATION_FONT_SMALL:
        if (!g_smallFont) {
            if (scale < 1000) scale = 1000;
            g_smallFont = CreateFontA(scale * -7 / 1000, 0, 0, 0, 0, 0, 0, 0, DEFAULT_CHARSET,
                OUT_RASTER_PRECIS, CLIP_DEFAULT_PRECIS, NONANTIALIASED_QUALITY, 0, "Small Fonts");
        }
        object = g_smallFont;
        break;
    case APPLICATION_FONT_TEXT:
        if (!g_textFont) {
            if (scale < 1000) scale = 1000;
            LoadResourceString(0x10, face, sizeof(face));
            ParseFontSpecification(face, &height, &charset, &weight);
            g_textFont = CreateFontA(height * scale / 1000, 0, 0, 0, weight, 0, 0, 0, charset,
                OUT_TT_PRECIS, CLIP_STROKE_PRECIS, NONANTIALIASED_QUALITY, 0, face);
        }
        object = g_textFont;
        break;
    case APPLICATION_FONT_TITLE:
        if (!g_titleFont) {
            LoadResourceString(0x11, face, sizeof(face));
            ParseFontSpecification(face, &height, &charset, &weight);
            g_titleFont = CreateFontA(height * scale / 1000, 0, 0, 0, weight, 0, 0, 0, charset,
                OUT_TT_PRECIS, CLIP_STROKE_PRECIS, NONANTIALIASED_QUALITY, 0, face);
        }
        object = g_titleFont;
        break;
    default:
        status = (ULONG)-1;
        // Unknown selectors fall back to the system font.
    case APPLICATION_FONT_SYSTEM:
        object = GetStockObject(SYSTEM_FIXED_FONT);
        break;
    }
    *result = object;
    return status;
}
