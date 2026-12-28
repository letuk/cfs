#include "modules/api_providers.h"
#include "app_window_internal.h"
#include "application/application_fonts.h"
#include <fs6/fs6api.h>
#include "graphics/palette_state.h"
#include <fs6/pixrect.h>

// Reconstruction-only helper. VC5 expands the color selection at each use.
// Indexed colors select the cached palette in 8-bit mode and the DIB color
// table otherwise. Direct colors store red, green and blue at bits 0, 16, 24.
inline COLORREF AppWindowTextColor(const AWIND* window, const ULONG& color)
{
    if (!(color & 0xffffff00)) {
        if (window->window_flags & 0x8000) {
            return RGB(g_graphicsPalette.colors[(BYTE)color].peRed,
                       g_graphicsPalette.colors[(BYTE)color].peGreen,
                       g_graphicsPalette.colors[(BYTE)color].peBlue);
        }
        return DIBINDEX(color);
    }
    return RGB((BYTE)color, (BYTE)(color >> 16), (BYTE)(color >> 24));
}

// Draws a status line at one of the TEXTPOS anchors. Windows with flag
// 0x10000 use the small upper-case font without a drop shadow; all others use
// the system font with a shadow in color 0.
// Original: COMBATFS.EXE 0x004135b0
// FUNCTION: COMBATFS 0x004135b0
ULONG PrintAppWindowText(AWIND* window, TEXTPOS position, ULONG color, char* text, int length)
{
    SIZE extent;
    HDC dc;
    int textLength;
    HGDIOBJ font;
    HGDIOBJ previousFont;
    char upperText[128];
    int x;
    int y;

    if (!window) return (ULONG)-1;
    if ((window->window_flags & 0x10000) && GetACP() != 932) {
        lstrcpynA(upperText, text, sizeof(upperText));
        CharUpperA(upperText);
        text = upperText;
        GetApplicationFont(APPLICATION_FONT_SMALL, &font);
    } else {
        GetApplicationFont(APPLICATION_FONT_SYSTEM, &font);
    }
    GetAppWindowDC(window, &dc);
    previousFont = SelectObject(dc, font);
    SetBkMode(dc, TRANSPARENT);
    textLength = lstrlenA(text);
    GetTextExtentPoint32A(dc, text, textLength, &extent);

    switch (position) {
    case UPPER_RIGHT_CORNER_LINE_1:
        x = window->blit_size.x - extent.cx - 4;
        y = 4;
        break;
    case UPPER_RIGHT_CORNER_LINE_2:
        x = window->blit_size.x - extent.cx - 4;
        y = extent.cy + 4;
        break;
    case UPPER_RIGHT_CORNER_LINE_3:
        x = window->blit_size.x - extent.cx - 4;
        y = extent.cy * 2 + 4;
        break;
    case UPPER_LEFT_CORNER_LINE_1:
        x = 4;
        y = 4;
        break;
    case UPPER_LEFT_CORNER_LINE_2:
        x = 4;
        y = extent.cy + 4;
        break;
    case UPPER_LEFT_CORNER_LINE_3:
        x = 4;
        y = extent.cy * 2 + 4;
        break;
    case LOWER_RIGHT_CORNER_LINE_1:
        x = window->blit_size.x - extent.cx - 4;
        // Retail jumps to 0x0041376a after choosing the right margin.
        goto lowerLine1;
    case LOWER_RIGHT_CORNER_LINE_2:
        x = window->blit_size.x - extent.cx - 4;
        if (window->window_flags & 0x60000000) y = window->blit_size.y - extent.cy * 2;
        else y = window->blit_size.y / 2 - extent.cy * 2;
        y -= 4;
        break;
    case LOWER_RIGHT_CORNER_LINE_3:
        x = window->blit_size.x - extent.cx - 4;
        // The third line shares the left corner height calculation at 0x004137e0.
        goto lowerLine3;
    case LOWER_LEFT_CORNER_LINE_1:
        x = 4;
lowerLine1:
        if (window->window_flags & 0x60000000) y = window->blit_size.y - extent.cy - 4;
        else y = window->blit_size.y / 2 - extent.cy - 4;
        break;
    case LOWER_LEFT_CORNER_LINE_2:
        x = 4;
        if (window->window_flags & 0x60000000) y = window->blit_size.y - extent.cy * 2;
        else y = window->blit_size.y / 2 - extent.cy * 2;
        y -= 4;
        break;
    case LOWER_LEFT_CORNER_LINE_3:
        x = 4;
lowerLine3:
        if (window->window_flags & 0x60000000) y = window->blit_size.y - extent.cy * 3 - 4;
        else y = window->blit_size.y / 2 - extent.cy * 3 - 4;
        break;
    case CENTERED_LINE_1:
        x = window->blit_size.x / 2 - extent.cx / 2;
        y = window->blit_size.y / 2 - extent.cy / 2 - extent.cy;
        break;
    case CENTERED_LINE_2:
        x = window->blit_size.x / 2 - extent.cx / 2;
        y = window->blit_size.y / 2 - extent.cy / 2;
        break;
    case CENTERED_LINE_3:
        x = window->blit_size.x / 2 - extent.cx / 2;
        y = window->blit_size.y / 2 + extent.cy / 2;
        break;
    default:
        // Retail returns here without restoring the font or releasing the DC.
        return (ULONG)-1;
    }

    COLORREF previousColor;
    if (!(window->window_flags & 0x10000)) {
        previousColor = SetTextColor(dc, AppWindowTextColor(window, 0));
        TextOutA(dc, x + 1, y + 1, text, textLength);
        SetTextColor(dc, previousColor);
    }
    previousColor = SetTextColor(dc, AppWindowTextColor(window, color));
    TextOutA(dc, x, y, text, textLength);
    SetTextColor(dc, previousColor);
    GdiFlush();
    SelectObject(dc, previousFont);
    ReleaseAppWindowDC(window, dc);
    return 0;
}

// Option bits of app_window_print_clip (names inferred from the DrawText
// formats they select).
enum
{
    PRINT_CLIP_CENTER = 0x2,
    PRINT_CLIP_TOP = 0x4,
    PRINT_CLIP_BOTTOM = 0x8,
    PRINT_CLIP_TOP_ALTERNATE = 0x10,
    PRINT_CLIP_SINGLE_LINE = 0x20,
    PRINT_CLIP_SHADOW = 0x40
};

// Draws text into a rectangle with DrawText. A color of -1 only measures the
// text into the rectangle; a background of -1 draws transparently.
// Original: COMBATFS.EXE 0x00413a30
// FUNCTION: COMBATFS 0x00413a30
ULONG PrintAppWindowTextClipped(AWIND* window, PIXRECT* rectangle, ULONG color,
    ULONG background, char* text, int font, ULONG options)
{
    HDC dc = NULL;
    HGDIOBJ fontObject = NULL;
    HGDIOBJ previousFont = NULL;
    ULONG status;
    UINT format = 0;

    if (!window) return 0;
    GetAppWindowDC(window, &dc);
    status = GetApplicationFont(font, &fontObject);
    if (status == 0) {
        previousFont = SelectObject(dc, fontObject);
        if (options & PRINT_CLIP_CENTER)
            format = DT_NOPREFIX | DT_NOCLIP | DT_SINGLELINE | DT_VCENTER | DT_CENTER;
        else if (options & PRINT_CLIP_BOTTOM)
            format = DT_NOPREFIX | DT_NOCLIP | DT_SINGLELINE | DT_BOTTOM | DT_CENTER;
        else if (options & PRINT_CLIP_TOP)
            format = DT_NOPREFIX | DT_NOCLIP | DT_SINGLELINE | DT_CENTER;
        else if (options & PRINT_CLIP_TOP_ALTERNATE)
            format = DT_NOPREFIX | DT_NOCLIP | DT_SINGLELINE | DT_CENTER;
        else if (options & PRINT_CLIP_SINGLE_LINE)
            format = DT_NOPREFIX | DT_NOCLIP | DT_SINGLELINE | DT_CENTER;
        else
            format = DT_EDITCONTROL | DT_WORDBREAK;

        if (color == (ULONG)-1) {
            DrawTextA(dc, text, -1, (RECT*)rectangle, format | DT_CALCRECT);
        } else {
            SetTextColor(dc, AppWindowTextColor(window, color));
            if (background != (ULONG)-1) {
                SetBkMode(dc, OPAQUE);
                SetBkColor(dc, AppWindowTextColor(window, background));
            } else {
                SetBkMode(dc, TRANSPARENT);
                if (options & PRINT_CLIP_SHADOW) {
                    RECT shadow;
                    shadow.left = rectangle->left + 1;
                    shadow.top = rectangle->top + 1;
                    shadow.right = rectangle->right + 1;
                    shadow.bottom = rectangle->bottom + 1;
                    SetTextColor(dc, RGB(0, 0, 0));
                    DrawTextA(dc, text, -1, &shadow, format);
                    SetTextColor(dc, AppWindowTextColor(window, color));
                }
            }
            DrawTextA(dc, text, -1, (RECT*)rectangle, format);
            GdiFlush();
        }
    }
    if (previousFont) SelectObject(dc, previousFont);
    if (dc) ReleaseAppWindowDC(window, dc);
    return status;
}
