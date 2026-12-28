#ifndef COMBATFS_APP_WINDOW_INTERNAL_H
#define COMBATFS_APP_WINDOW_INTERNAL_H
#include <fs6/app_window.h>
#include "modules/modules.h"
#include <fs6/fs6api.h>
#include <fs6/pixrect.h>
#include "memory/record_array.h"
#include <fs6/rgb32.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct IDirectDrawClipper IDirectDrawClipper;

// Inferred private C ABI allocated as 0x94 bytes by 0x00412da0. Reserved
// ranges retain unresolved contents; field names are reconstruction names.
typedef struct AppWindowData AppWindowData;
struct AppWindowData
{
    unsigned generation;
    // g_windowOverlayGeneration when the screen rectangle was last updated.
    unsigned overlayGeneration;
    BYTE reserved08[4];
    RECT screenRect;
    char* pixels;
    LONG pitch;
    HWND child;
    HWND floating;
    HWND tooltip;
    HBITMAP bitmap;
    HDC windowDC;
    HDC dc;
    // Cursor selected by the mouse rectangle under the pointer.
    HCURSOR cursor;
    HRGN region;
    DWORD paletteFlags;
    LONG imageToClientX;
    LONG imageToClientY;
    LONG clientToImageX;
    LONG clientToImageY;
    // Pending PIXRECT invalidations; app_window_rect_add merges each new
    // rectangle into an existing record when it lies within 16 pixels.
    RecordArray dirtyRectangles;
    // Registered MOUSERECT streams; count gates dialog-window input focus.
    RecordArray mouseRectangles;
    // Clipper for presenting the window on the primary surface.
    IDirectDrawClipper* clipper;
};
typedef char VerifyAppWindowData[
    sizeof(AppWindowData) == 0x94 && offsetof(AppWindowData, screenRect) == 0xc &&
    offsetof(AppWindowData, pixels) == 0x1c && offsetof(AppWindowData, pitch) == 0x20 &&
    offsetof(AppWindowData, child) == 0x24 && offsetof(AppWindowData, floating) == 0x28 &&
    offsetof(AppWindowData, tooltip) == 0x2c && offsetof(AppWindowData, bitmap) == 0x30 &&
    offsetof(AppWindowData, windowDC) == 0x34 && offsetof(AppWindowData, dc) == 0x38 &&
    offsetof(AppWindowData, region) == 0x40 && offsetof(AppWindowData, paletteFlags) == 0x44 &&
    offsetof(AppWindowData, imageToClientX) == 0x48 && offsetof(AppWindowData, imageToClientY) == 0x4c &&
    offsetof(AppWindowData, clientToImageX) == 0x50 && offsetof(AppWindowData, clientToImageY) == 0x54 &&
    offsetof(AppWindowData, dirtyRectangles) == 0x58 &&
    offsetof(AppWindowData, mouseRectangles) == 0x74 && sizeof(RecordArray) == 0x1c ? 1 : -1];

extern HGDIOBJ g_previousWindowBitmap;
extern IMG_FORMAT g_previousWindowImageFormat;
ULONG LockAppWindowImage(AWIND* window);
ULONG UnlockAppWindowImage(AWIND* window);
ULONG GetAppWindowDC(AWIND* window, HDC* dc);
ULONG ReleaseAppWindowDC(AWIND* window, HDC dc);

typedef struct AppWindowPaletteCache AppWindowPaletteCache;
struct AppWindowPaletteCache
{
    ULONG colors[256];
    IMG_FORMAT format;
    unsigned generation;
};
typedef char VerifyAppWindowPaletteCache[
    sizeof(AppWindowPaletteCache) == 0x408 &&
    offsetof(AppWindowPaletteCache, format) == 0x400 &&
    offsetof(AppWindowPaletteCache, generation) == 0x404 ? 1 : -1];
extern AppWindowPaletteCache g_windowPaletteCache;
extern AppWindowPaletteCache g_windowPaletteCacheAlternate;
const ULONG* GetAppWindowConvertedPalette(IMAGE* destination, AWIND* window);
extern RecordArray g_windowLayoutRecords;
extern RECT g_appWindowClientRect;
extern LONG g_unitToPixelX;
extern LONG g_unitToPixelY;
extern BOOL g_mainWindowSizeMoveActive;
void UpdateAppWindowPixelBox(AWIND* window);
void UpdateAppWindowUnitBox(AWIND* window);
void AlignAppWindowPosition(AWIND* window);

// Leading fields of the view block that window selection reads; the
// remaining layout is not recovered.
typedef struct ViewBlockPrefix ViewBlockPrefix;
struct ViewBlockPrefix
{
    BYTE reserved00[0x10];
    ULONG reserved10;
    ULONG viewMode;
    BYTE reserved18[0xc4 - 0x18];
    // Secondary view option checked by the window context menu (0 or 1).
    ULONG viewOption;
};
typedef char VerifyViewBlockPrefix[offsetof(ViewBlockPrefix, viewOption) == 0xc4 ? 1 : -1];

extern int g_fixedWindowCount;
extern int g_fixedWindowAtOriginCount;
void UpdateAppWindowSelection();
void CompositeFixedWindows(AWIND* view);
void FitFixedWindowToView(AWIND* view, AWIND* window);
void UpdateAppWindowScreenRect(AWIND* window);
void* BlitAppWindowDirtyRectangle(void* record, void* context);
void ReleaseAppWindowClipper(AWIND* window);
void UpdateAppWindowStacking();

// Verified 0x44-byte shared-image record, keyed by offscreen_num. The members
// table consumes entries whose first field is AWIND*; its remaining fields
// have not yet been recovered and are not represented as a complete type.
typedef struct WindowLayoutRecord WindowLayoutRecord;
struct WindowLayoutRecord
{
    ULONG id;
    IMAGE image;
    HBITMAP bitmap;
    RecordArray members;
};
typedef struct WindowLayoutMemberPrefix { AWIND* window; } WindowLayoutMemberPrefix;
typedef char VerifyWindowLayoutRecord[sizeof(WindowLayoutRecord) == 0x44 &&
    offsetof(WindowLayoutRecord, image) == 4 && offsetof(WindowLayoutRecord, bitmap) == 0x24 &&
    offsetof(WindowLayoutRecord, members) == 0x28 ? 1 : -1];
void* AccumulateWindowLayoutSize(void* record, void* context);
void* BindWindowLayoutImage(void* record, void* context);
void ReleaseWindowLayoutRecords();
// Window stacking list rooted at 0x0041e54c. Layer nodes are kept in
// descending AWIND::layer order; each holds its windows front to back.
typedef struct AppWindowNode AppWindowNode;
struct AppWindowNode
{
    AWIND* window;
    AppWindowNode* next;
};
typedef struct AppWindowLayer AppWindowLayer;
struct AppWindowLayer
{
    ULONG layer;
    AppWindowNode* windows;
    AppWindowLayer* next;
};
extern AppWindowLayer* g_appWindowLayers;
void ApplyAppWindowZOrder();
void InsertAppWindowLayer(AWIND* window);
void RemoveAppWindowLayer(AWIND* window);

// Window services published through the FS6API table.
ULONG OpenAppWindow(AWIND* window);
void CloseAppWindow(AWIND* window);
ULONG OpenAppWindowDialog(void* dialog, AWIND* window);
void CloseAppWindowDialog(AWIND* window);
void SetAppWindow(AWIND* window);
void SetAppWindowText(AWIND* window);
void UpdateAppWindow(AWIND* window);
void AddAppWindowRectangle(AWIND* window, PIXRECT* rectangle);
ULONG BringAppWindowToFront(AWIND* window);
ULONG GetAppWindowOrder(AWIND** result, ULONG layerId, ULONG index);
ULONG SetAppWindowColorTable(AWIND* window, RGB32* colors, ULONG count);
ULONG PrintAppWindowText(AWIND* window, TEXTPOS position, ULONG color, char* text, int length);
ULONG PrintAppWindowTextClipped(AWIND* window, PIXRECT* rectangle, ULONG color,
    ULONG background, char* text, int font, ULONG options);

#ifdef __cplusplus
}
#endif

#endif
