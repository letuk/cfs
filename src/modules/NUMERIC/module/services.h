#ifndef NUMERIC_SERVICES_H
#define NUMERIC_SERVICES_H

#include <fs6/fs6api.h>

// UTIL.DLL, module 20. Only the slots in use have a prototype.
typedef struct UtilityLinkage {
    FS6LINK header;
    void* unknown18[38];
    void (*longitudeToBinaryAngle)(double* angle, const ANGL48* longitude); // +0xb0, retail target 0x20aa4cd0
    void* unknownb4;
    void (*latitudeToMeters)(double* meters, const SIF48* latitude); // +0xb8, retail target 0x20aa4d70
} UtilityLinkage;
typedef char CheckUtilityLinkage[sizeof(UtilityLinkage) == 0xbc ? 1 : -1];

#endif
