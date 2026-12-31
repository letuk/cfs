#ifndef REALITY_IMPORTS_H
#define REALITY_IMPORTS_H

#include <fs6/fs6api.h>
#include "module/services.h"

typedef struct RealityImports {
    struct { int module; FS6API* link; } api;
    struct { int module; GLOBAL* state; } global;
    struct { int module; AiPlayerLinkage* link; } aiPlayer;
    struct { int module; EventLinkage* link; } events;
    struct { int module; ControlLinkage* link; } controls;
    struct { int module; DemoLinkage* link; } demo;
    ModuleImport flight;
    struct { int module; Graphics2DLinkage* link; } graphics2D;
    struct { int module; MainLinkage* link; } main;
    struct { int module; NumericLinkage* link; } numeric;
    struct { int module; SoundLinkage* link; } sound;
    struct { int module; UtilityLinkage* link; } utility;
    struct { int module; WindowLinkage* link; } windows;
    struct { int module; MessageLinkage* link; } messages;
    ModuleImport end;
} RealityImports;
typedef char CheckRealityImports[sizeof(RealityImports) == 0x78 ? 1 : -1];

extern __declspec(dllexport) RealityImports ImportTable;

#endif
