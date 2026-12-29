#ifndef ADVDRV_ADVENTURE_H
#define ADVDRV_ADVENTURE_H

#include <fs6/file_types.h>
#include <fs6/fs6api.h>

// Compiled programs begin with this header. The offsets count from its start.
typedef struct AdventureHeader {
    char signature[16];
    char title[64];
    char description[0x100];
    int majorVersion; // +0x150
    int minorVersion;
    unsigned checksum; // Of the whole file behind the header.
    unsigned stringCount; // +0x15c, since version 6.1
    unsigned stringsOffset; // End of the variables.
    unsigned variablesOffset; // End of the code.
    char unknown168[0x98];
} AdventureHeader;
typedef char CheckAdventureHeader[offsetof(AdventureHeader, majorVersion) == 0x150 &&
    offsetof(AdventureHeader, variablesOffset) == 0x164 && sizeof(AdventureHeader) == 0x200 ? 1 : -1];

extern unsigned g_frameChain; // Event chain that runs the program

void ModuleInit(void); // 0x20611020
void ModuleDeinit(void); // 0x20611100

int IsAdventureRunning(FILETYPE* type); // 0x20611140
void StopAdventure(void); // 0x20611170
void StartAdventure(void); // 0x206111d0
void LoadAdventure(char* path, FILETYPE type); // 0x206111f0
int ReadHeader(AFILE* file, AdventureHeader* header); // 0x206115c0
int CheckHeader(AdventureHeader* header); // 0x20611610
void ResetProgram(void); // 0x206116b0
void FreeProgram(void); // 0x206117b0
void ClearMessages(void); // 0x20611820
void IgnoreFlightLoad(int ignore); // 0x20611840
int HandleNotification(unsigned notification, unsigned data); // 0x20611850
int RunFrame(unsigned value, unsigned data); // 0x20611930
void RecordPosition(unsigned value, unsigned data); // 0x20611ba0

#endif
