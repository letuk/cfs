#ifndef ADVDRV_TRIGGERS_H
#define ADVDRV_TRIGGERS_H

extern unsigned long g_maxTriggers;
extern int g_triggerCount;

void AddConditionTrigger(unsigned char* condition); // 0x20617ec0
void RemoveConditionTrigger(unsigned char* condition); // 0x20617fa0
void AddEdgeTrigger(unsigned char* condition); // 0x20617fc0
void RemoveEdgeTrigger(unsigned char* condition); // 0x20617ff0
void AddChangeTrigger(unsigned char* condition); // 0x20618000
void RemoveChangeTrigger(unsigned char* condition); // 0x20618030
void FreeTriggers(void); // 0x20618040
int CheckNextTrigger(int* target); // 0x20618090
void RemoveTrigger(int target); // 0x206181f0

unsigned char* SkipExpression(unsigned char* code); // 0x20618330

#endif
