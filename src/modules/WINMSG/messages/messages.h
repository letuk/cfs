#ifndef WINMSG_MESSAGES_H
#define WINMSG_MESSAGES_H

#include "lists/list.h"

// Messages are numbered by their sender. Types 1, 2, 3 and 6 can scroll.
#define MESSAGE_TYPE_COUNT 7

void ModuleInit(void); // 0x20ae1240
void ModuleDeinit(void); // 0x20ae13f0

ListNode* ShowMessage(char* text, int type, unsigned ticks, int append); // 0x20ae1510
void HideMessages(int type); // 0x20ae1670
void ClearMessages(void); // 0x20ae16e0
int HasMessage(int type); // 0x20ae1700

#endif
