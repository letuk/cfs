#include "application/application_busy.h"
#include "graphics_initialization.h"
#include "graphics_release.h"

// GLOBAL: COMBATFS 0x0041e6a4
CursorBitmap* g_cursorBitmap = NULL;
// GLOBAL: COMBATFS 0x0041e6a8
HICON g_arrowCursorCopy = NULL;
// GLOBAL: COMBATFS 0x0041e6ac
HICON g_waitCursorCopy = NULL;
// GLOBAL: COMBATFS 0x0041e6b0
HICON g_verticalCursorCopy = NULL;
// GLOBAL: COMBATFS 0x0041e6b4
HICON g_horizontalCursorCopy = NULL;
// GLOBAL: COMBATFS 0x0041e6b8
HICON g_diagonalCursorCopy = NULL;
// GLOBAL: COMBATFS 0x0041e6bc
HICON g_otherDiagonalCursorCopy = NULL;

// Original: COMBATFS.EXE 0x00417360
// FUNCTION: COMBATFS 0x00417360
BOOL SelectHardwareCursor(HWND, WPARAM, LPARAM hitTest)
{
    if (!g_flipChainActive || g_graphicsWindowState != 1 || !g_backSurface || !g_arrowCursorCopy)
        return FALSE;
    HCURSOR cursor;
    switch (LOWORD(hitTest)) {
    case HTCLIENT:
    case HTCAPTION:
        cursor = g_arrowCursorCopy;
        break;
    case HTLEFT:
    case HTRIGHT:
        cursor = g_horizontalCursorCopy;
        break;
    case HTTOP:
        cursor = g_verticalCursorCopy;
        break;
    case HTBOTTOM:
        cursor = g_verticalCursorCopy;
        break;
    case HTTOPLEFT:
        cursor = g_diagonalCursorCopy;
        break;
    case HTBOTTOMRIGHT:
        cursor = g_diagonalCursorCopy;
        break;
    case HTTOPRIGHT:
        cursor = g_otherDiagonalCursorCopy;
        break;
    case HTBOTTOMLEFT:
        cursor = g_otherDiagonalCursorCopy;
        break;
    default:
        cursor = g_arrowCursorCopy;
        break;
    }
    if (g_applicationBusy) cursor = g_waitCursorCopy;
    SetCursor(cursor);
    return TRUE;
}
