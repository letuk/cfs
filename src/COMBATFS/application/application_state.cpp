#include "application_state.h"
#include "application_startup.h"
#include "application_callbacks.h"
#include "application_busy.h"
#include "application_loop.h"
#include "application_services.h"
#include "input/mouse_sense.h"
#include "ui/window_mode.h"
#include "input/mouse_yoke.h"
#include "graphics/display.h"
#include "graphics/graphics_initialization.h"
#include "ui/app_window_internal.h"

// Shared application, callback and window state in retail address order.
// Explicit initialization keeps VC5 from reordering these definitions.
// GLOBAL: COMBATFS 0x0041c8cc
HWND g_mainWindow = NULL;
// GLOBAL: COMBATFS 0x0041c8d0
HMENU g_mainMenu = NULL;
// GLOBAL: COMBATFS 0x0041c8d4
UINT g_applicationTimerPeriod = 0;
// GLOBAL: COMBATFS 0x0041c8d8
UINT g_applicationTimerId = 0;
// GLOBAL: COMBATFS 0x0041c8dc
BOOL g_mouseYokeActive = FALSE;
// GLOBAL: COMBATFS 0x0041c8e0
MouseYokeHandler g_mouseYokeHandler = NULL;
// GLOBAL: COMBATFS 0x0041c8e4
BOOL g_menuDisabled = FALSE;
// GLOBAL: COMBATFS 0x0041c8e8
HINSTANCE g_instance = NULL;
// GLOBAL: COMBATFS 0x0041c8ec
HMODULE g_languageModule = NULL;
// GLOBAL: COMBATFS 0x0041c8f0
ApplicationFrameHandler g_applicationFrameHandler = NULL;
// GLOBAL: COMBATFS 0x0041c8f4
ApplicationEventHandler g_applicationEventHandler = NULL;
// GLOBAL: COMBATFS 0x0041c8f8
ApplicationTimerHandler g_applicationTimerHandler = NULL;
// GLOBAL: COMBATFS 0x0041c8fc
ApplicationStartupHandler g_applicationStartupHandler = NULL;
// GLOBAL: COMBATFS 0x0041c900
ApplicationCloseHandler g_applicationCloseHandler = NULL;
// GLOBAL: COMBATFS 0x0041c904
ApplicationDetailHandler g_applicationDetailHandler = NULL;
// GLOBAL: COMBATFS 0x0041c908
int g_applicationMode = 0;
// GLOBAL: COMBATFS 0x0041c90c
BOOL g_applicationResetFrameTime = FALSE;
// GLOBAL: COMBATFS 0x0041c910
ULONG g_applicationElapsedTime = 0;
// GLOBAL: COMBATFS 0x0041c914
int g_fullscreenMode = 0;
// GLOBAL: COMBATFS 0x0041c918
int g_graphicsWindowState = 0;
// GLOBAL: COMBATFS 0x0041c91c
BOOL g_applicationBusy = FALSE;
// GLOBAL: COMBATFS 0x0041c920
BOOL g_mainWindowSizeMoveActive = FALSE;
// GLOBAL: COMBATFS 0x0041c924
BOOL g_forceCompatibilityDisplay = FALSE;
// GLOBAL: COMBATFS 0x0041c928
BOOL g_shutdownRequested = FALSE;

// Initial UI settings stored together immediately before the display palettes.
// GLOBAL: COMBATFS 0x0041b214
int g_cursorIdleDelay = 100;
// GLOBAL: COMBATFS 0x0041b218
BOOL g_cursorAutoHideEnabled = TRUE;
// GLOBAL: COMBATFS 0x0041b21c
BOOL g_mouseSenseHelpEnabled = TRUE;
// GLOBAL: COMBATFS 0x0041b220
BOOL g_fullscreenMenuHidden = TRUE;
// GLOBAL: COMBATFS 0x0041b224
BOOL g_applicationVisible = TRUE;
