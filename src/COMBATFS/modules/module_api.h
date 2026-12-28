#ifndef COMBATFS_MODULE_API_H
#define COMBATFS_MODULE_API_H

#include "files/files.h"
#include "modules.h"

#ifdef __cplusplus
extern "C" {
#endif

// FS6API module providers; names are inferred.
ULONG LoadApiModule(FS6LINK** linkage, char* name, FILETYPE type);
ULONG UnloadApiModule(FS6LINK** linkage);
ULONG IncrementApiModuleReferences(FS6LINK** linkage);

#ifdef __cplusplus
}
#endif

#endif
