#ifndef WINMSG_LINKAGE_H
#define WINMSG_LINKAGE_H

#include <fs6/fs6link.h>
#include "messages/messages.h"

typedef struct MessageLinkage {
    FS6LINK header;
    ListNode* (*show)(char* text, int type, unsigned ticks, int append); // +0x18
    void (*hide)(int type); // +0x1c
    void (*clear)(void); // +0x20
    int (*isShown)(int type); // +0x24
} MessageLinkage;
typedef char CheckMessageLinkage[sizeof(MessageLinkage) == 0x28 ? 1 : -1];

extern __declspec(dllexport) MessageLinkage Linkage;

#endif
