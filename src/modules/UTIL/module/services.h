#ifndef UTIL_SERVICES_H
#define UTIL_SERVICES_H

#include <fs6/fs6link.h>

// NUMERIC.DLL, module 17.
typedef struct NumericLinkage {
    FS6LINK header;
    char* (*formatValue)(const void* value, int format, char* text); // +0x18, retail target 0x20a23e00
    int (*parseValue)(const char* text, int format, void* value); // +0x1c, retail target 0x20a211f8
} NumericLinkage;
typedef char CheckNumericLinkage[sizeof(NumericLinkage) == 0x20 ? 1 : -1];

#endif
