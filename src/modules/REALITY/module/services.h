#ifndef REALITY_SERVICES_H
#define REALITY_SERVICES_H

#include <fs6/fs6link.h>
#include <fs6/global.h>
#include <fs6/app_window.h>

// CHAIN.DLL, module 4. Prototypes from src/modules/CHAIN/module/linkage.h.
typedef void (*EventHandler)(unsigned value, unsigned data);
typedef struct EventLinkage {
    FS6LINK header;
    int (*add)(unsigned chain, EventHandler handler);
    int (*remove)(unsigned chain, EventHandler handler);
    void (*post)(unsigned chain, unsigned value, unsigned data);
} EventLinkage;

// AI_PLAYR.DLL, module 38. The addresses in this file are the retail targets.
typedef struct AiPlayerLinkage {
    FS6LINK header;
    void* unused[62];
    void (*handleCrash)(void); // +0x110, 0x2062d7e0
} AiPlayerLinkage;

// CONTROLS.DLL, module 16.
typedef struct ControlLinkage {
    FS6LINK header;
    void* unused[17];
    void (*setControl)(int control, int enabled); // +0x5c, 0x206f1410
} ControlLinkage;

// DEMO.DLL, module 7.
typedef struct DemoLinkage {
    FS6LINK header;
    void* unused[9];
    int (*getReplayPosition)(int offset, LATLONALT* position); // +0x3c, 0x207144d1
} DemoLinkage;

// G2D.DLL, module 13. Draws with GLOBAL::color_var.
typedef struct Graphics2DLinkage {
    FS6LINK header;
    void* unused[5];
    void (*drawHorizontalLine)(const IMAGE* image, int left, int right, int y);
    void (*drawVerticalLine)(const IMAGE* image, int x, int top, int bottom);
    void (*drawLine)(const IMAGE* image, int fromX, int fromY, int toX, int toY);
} Graphics2DLinkage;

// MAIN.DLL, module 3. Prototypes from src/modules/MAIN/module/linkage.h.
typedef struct MainLinkage {
    FS6LINK header;
    void* unused[6];
    void (*disableMenus)(void);
    void (*enableMenus)(void);
} MainLinkage;

// NUMERIC.DLL, module 17. Prototype from src/modules/NUMERIC/module/linkage.h.
typedef struct NumericLinkage {
    FS6LINK header;
    char* (*formatValue)(const void* value, int format, char* text);
} NumericLinkage;

// SOUND.DLL, module 39.
typedef struct CrashSound {
    int type;
    void (*finished)(void);
} CrashSound;

typedef struct SoundLinkage {
    FS6LINK header;
    void* unused[11];
    int (*control)(int sound, const CrashSound* data);
} SoundLinkage;

// UTIL.DLL, module 20. Prototypes from src/modules/UTIL/module/linkage.h.
typedef struct DialogField DialogField;
typedef struct UtilityLinkage {
    FS6LINK header;
    void* unused18[17];
    int (*random)(void);
    int (*random32)(void);
    void* unused64[7];
    int (*writeDialogFields)(DialogField* fields, int count, void* dialog);
    void* unused84[13];
    void (*latitudeToDouble)(double* meters, const SIF48* latitude);
} UtilityLinkage;

// WINDOW.DLL, module 10.
typedef struct WindowLinkage {
    FS6LINK header;
    void* unused[18];
    int (*setViewMode)(AWIND* window, int viewMode);
} WindowLinkage;

// WINMSG.DLL, module 22. Prototype from src/modules/WINMSG/module/linkage.h.
typedef struct MessageLinkage {
    FS6LINK header;
    struct ListNode* (*show)(char* text, int type, unsigned ticks, int append);
} MessageLinkage;

#endif
