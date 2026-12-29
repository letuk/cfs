#ifndef NUMERIC_LINKAGE_H
#define NUMERIC_LINKAGE_H

#include "module/imports.h"

void ModuleInit(void); // 0x20a25620
void ModuleDeinit(void); // 0x20a256e0

// Assembler, formatting/value_formatter.asm
char* FormatValue(const void* value, int format, char* text); // 0x20a23e00

// Assembler, parsing/value_parser.asm
int ParseValue(const char* text, int format, void* value); // 0x20a211f8
int ParseValueInRange(const char* text, int format, void* value, const void* limits); // 0x20a21215

// text/print_text.c
int __cdecl PrintText(char* text, const char* format, ...); // 0x20a25600

typedef struct NumericLinkage {
    FS6LINK header;
    char* (*formatValue)(const void* value, int format, char* text); // +0x18
    int (*parseValue)(const char* text, int format, void* value); // +0x1c
    int (__cdecl *printText)(char* text, const char* format, ...); // +0x20
    int (*parseValueInRange)(const char* text, int format, void* value, const void* limits); // +0x24
} NumericLinkage;
typedef char CheckNumericLinkage[sizeof(NumericLinkage) == 0x28 ? 1 : -1];

extern __declspec(dllexport) NumericLinkage Linkage;

#endif
