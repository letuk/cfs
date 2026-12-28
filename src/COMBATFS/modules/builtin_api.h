#ifndef COMBATFS_BUILTIN_API_H
#define COMBATFS_BUILTIN_API_H

#include <fs6/fs6api.h>

#ifdef __cplusplus
extern "C" {
#endif

// Original: COMBATFS.EXE 0x0041bc80.
extern FS6API g_builtinApi;

// Verified C interface prefix used by the native module loader.
typedef char VerifyBuiltinApiPrefix[
    sizeof(FS6LINK) == 24 &&
    offsetof(FS6API, ModuleID) == offsetof(FS6LINK, ModuleID) &&
    offsetof(FS6API, ModuleInit) == offsetof(FS6LINK, ModuleInit) &&
    offsetof(FS6API, ModuleDeinit) == offsetof(FS6LINK, ModuleDeinit) &&
    offsetof(FS6API, ModuleFlags) == offsetof(FS6LINK, ModuleFlags) &&
    offsetof(FS6API, ModulePriority) == offsetof(FS6LINK, ModulePriority) &&
    offsetof(FS6API, DialogTable) == offsetof(FS6LINK, DialogTable) &&
    offsetof(FS6API, application_open) == sizeof(FS6LINK) ? 1 : -1];

#ifdef __cplusplus
}
#endif

#endif
