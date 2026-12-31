#ifndef GLOBAL_LINKAGE_H
#define GLOBAL_LINKAGE_H

#include <fs6/global.h>

extern __declspec(dllexport) GLOBAL Linkage;
extern __declspec(dllexport) ModuleImport ImportTable[3];

#endif
