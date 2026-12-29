#ifndef UTIL_MESSAGES_H
#define UTIL_MESSAGES_H

#include "module/imports.h"

// Parameter block of the modeless message, dialog 3.
typedef struct ProgressMessage {
    int unknown00;
    int (*initialize)(void* dialog); // +0x04
    int icon; // +0x08
    int open; // +0x0c
    int unknown10[5];
    char* text; // +0x24
} ProgressMessage;
typedef char CheckProgressMessage[sizeof(ProgressMessage) == 0x28 ? 1 : -1];

// Up to five texts or string IDs. The last argument selects the separator between them.
int ShowMessage(int buttons, int icon, const char* first, const char* second, const char* third,
    const char* fourth, const char* fifth, int separate); // 0x20aa37c0
int ShowProgress(ProgressMessage** progress, int icon, const char* first, const char* second, const char* third,
    const char* fourth, const char* fifth, int separate); // 0x20aa3850
int CloseProgress(ProgressMessage** progress); // 0x20aa38f0

#endif
