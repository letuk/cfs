#include "app_window_services_internal.h"
#include "app_window_internal.h"
#include "dialog_registry.h"
#include "window_mode.h"
#include "graphics/display.h"
#include "graphics/graphics_overlay.h"
#include "application/application_timer.h"
#include "input/mouse_yoke.h"

// Shared C storage. VC5 LINK places these COMMON symbols by size-dependent
// alignment and the symbol order supplied by COMBATFS.common.

// GLOBAL: COMBATFS 0x0041ff6c
unsigned g_windowOverlayGeneration;

// GLOBAL: COMBATFS 0x00420780
RECT g_appWindowClientRect;
// Pixels per window unit in 16.16 fixed point. The main client area spans
// 0x2000 units horizontally and 0x1800 units vertically.
// GLOBAL: COMBATFS 0x004201e8
LONG g_unitToPixelX;
// GLOBAL: COMBATFS 0x00420790
LONG g_unitToPixelY;

// GLOBAL: COMBATFS 0x0041fe80
unsigned g_displayGeneration;

// GLOBAL: COMBATFS 0x004209d0
RECT g_defaultWindowRect;

// GLOBAL: COMBATFS 0x0041ff84
BOOL g_windowWasMaximized;
// GLOBAL: COMBATFS 0x0041ff90
RECT g_savedWindowRect;

// GLOBAL: COMBATFS 0x00420798
POINT g_mouseYokeCenter;

// GLOBAL: COMBATFS 0x004209e0
AppWindowInput g_repeatedInputMessage;

// GLOBAL: COMBATFS 0x00420424
ULONG g_inputRepeatDelay;
// GLOBAL: COMBATFS 0x00420664
ULONG g_inputRepeatInterval;

// Visible fixed windows and the subset positioned at the origin.
// GLOBAL: COMBATFS 0x0041ff74
int g_fixedWindowCount;
// GLOBAL: COMBATFS 0x0041ff70
int g_fixedWindowAtOriginCount;

// Client position and help context of the last right-clicked rectangle.
// GLOBAL: COMBATFS 0x0041ff78
POINT g_mouseSenseHelpPoint;
// GLOBAL: COMBATFS 0x0041ff80
DWORD g_mouseSenseHelpContext;

// GLOBAL: COMBATFS 0x0041fe88
POINT g_mouseYokeSavedPosition;

// The extent is bounded by the next known global at 0x0041ff68.
// GLOBAL: COMBATFS 0x0041fea0
DialogStackEntry g_dialogStack[25];
