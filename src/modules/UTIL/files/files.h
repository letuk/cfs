#ifndef UTIL_FILES_H
#define UTIL_FILES_H

#include "module/imports.h"

// Element of the list that FindFiles allocates.
typedef struct FoundFile {
    char path[MAX_PATH];
    unsigned long size;
} FoundFile;
typedef char CheckFoundFile[sizeof(FoundFile) == 0x108 ? 1 : -1];

// Element of the lists that FindFlights allocates.
typedef struct FoundFlight {
    char title[0x100];
    char description[0x400];
    char details[0x400]; // +0x500.
    char path[MAX_PATH]; // +0x900
    int editable; // Zero for entries of the first folder.
    int unknowna08[9];
} FoundFlight;
typedef char CheckFoundFlight[offsetof(FoundFlight, path) == 0x900 &&
    offsetof(FoundFlight, editable) == 0xa04 && sizeof(FoundFlight) == 0xa2c ? 1 : -1];

int FindFiles(FoundFile** files, unsigned* count, const char* directory, const char* pattern, FILETYPE type); // 0x20aa2120
int FindFlights(unsigned folderId, unsigned secondFolderId, FILETYPE type, unsigned* count, FoundFlight** flights,
    int (*readTitle)(char* path, char* title), int (*readDescription)(char* path, char* description),
    int (*readDetails)(char* path, char* details), int order); // 0x20aa24a0
char* LongerText(char* first, char* second); // 0x20aa2840
int DirectoryExists(const char* path); // 0x20aa2310

void InitializeChecksum(void); // 0x20aa20a0
unsigned CalculateChecksum(const unsigned char* data, unsigned size); // 0x20aa20e0

#endif
