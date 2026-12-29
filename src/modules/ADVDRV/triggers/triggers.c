#include "triggers/triggers.h"
#include "adventure/adventure.h"
#include "interpreter/interpreter.h"
#include "module/imports.h"

#define IDS_TOO_MANY_TRIGGERS 0xf43a

typedef enum TriggerKind {
    TRIGGER_CONDITION, // Checks the condition every time
    TRIGGER_EDGE, // Reacts when the condition becomes true or false
    TRIGGER_CHANGE // Reacts when the value changes
} TriggerKind;

typedef struct Trigger {
    TriggerKind kind;
    unsigned char* condition; // Expression in the program
    unsigned char* operands; // Behind the expression
    struct Trigger* next;
} Trigger;

// Operands of the conditions and edges
typedef struct ConditionOperands {
    int targets[2]; // For true and false
} ConditionOperands;

Trigger* AddTrigger(void);
void RemoveTriggerOfKind(TriggerKind kind, unsigned char* condition);
Trigger* UnlinkTrigger(Trigger* previous, Trigger* trigger);

// Read from the entry MAX_EVENTS of the configuration.
// GLOBAL: ADVDRV 0x2061b330
unsigned long g_maxTriggers = 200;

// GLOBAL: ADVDRV 0x2061ba78
int g_triggerCount = 0;

// GLOBAL: ADVDRV 0x2061ba7c
Trigger* g_firstTrigger = NULL;

// GLOBAL: ADVDRV 0x2061ba80
Trigger* g_lastTrigger = NULL;

// GLOBAL: ADVDRV 0x2061ba84
Trigger* g_nextTrigger = NULL;

// Original: ADVDRV.DLL 0x20617ec0
// FUNCTION: ADVDRV 0x20617ec0
void AddConditionTrigger(unsigned char* condition)
{
    Trigger* trigger = AddTrigger();

    if (trigger) {
        trigger->kind = TRIGGER_CONDITION;
        trigger->condition = condition;
        trigger->operands = SkipExpression(condition);
    }
}

// Does not check whether the allocation succeeded.
// Original: ADVDRV.DLL 0x20617ef0
// FUNCTION: ADVDRV 0x20617ef0
Trigger* AddTrigger(void)
{
    Trigger* trigger;

    if ((unsigned long)g_triggerCount == g_maxTriggers) {
        ImportTable.utility.link->showMessage(1, 1, (char*)IDS_TOO_MANY_TRIGGERS, 0, 0, 0, 0, 0);
        StopAdventure();
        return NULL;
    }
    ImportTable.api.link->memory_alloc(1, sizeof(Trigger), (void**)&trigger, 0);
    trigger->next = NULL;
    if (!g_firstTrigger) {
        g_firstTrigger = trigger;
        g_lastTrigger = trigger;
        g_nextTrigger = trigger;
    } else {
        g_lastTrigger->next = trigger;
        g_lastTrigger = trigger;
    }
    ++g_triggerCount;
    return trigger;
}

// Original: ADVDRV.DLL 0x20617fa0
// FUNCTION: ADVDRV 0x20617fa0
void RemoveConditionTrigger(unsigned char* condition)
{
    RemoveTriggerOfKind(TRIGGER_CONDITION, condition);
}

// Empty in the original.
// Original: ADVDRV.DLL 0x20617fb0
// FUNCTION: ADVDRV 0x20617fb0
void RemoveTriggerOfKind(TriggerKind kind, unsigned char* condition)
{
}

// Original: ADVDRV.DLL 0x20617fc0
// FUNCTION: ADVDRV 0x20617fc0
void AddEdgeTrigger(unsigned char* condition)
{
    Trigger* trigger = AddTrigger();

    if (trigger) {
        trigger->kind = TRIGGER_EDGE;
        trigger->condition = condition;
        trigger->operands = SkipExpression(condition);
    }
}

// Original: ADVDRV.DLL 0x20617ff0
// FUNCTION: ADVDRV 0x20617ff0
void RemoveEdgeTrigger(unsigned char* condition)
{
    RemoveTriggerOfKind(TRIGGER_EDGE, condition);
}

// Original: ADVDRV.DLL 0x20618000
// FUNCTION: ADVDRV 0x20618000
void AddChangeTrigger(unsigned char* condition)
{
    Trigger* trigger = AddTrigger();

    if (trigger) {
        trigger->kind = TRIGGER_CHANGE;
        trigger->condition = condition;
        trigger->operands = SkipExpression(condition);
    }
}

// Original: ADVDRV.DLL 0x20618030
// FUNCTION: ADVDRV 0x20618030
void RemoveChangeTrigger(unsigned char* condition)
{
    RemoveTriggerOfKind(TRIGGER_CHANGE, condition);
}

// Original: ADVDRV.DLL 0x20618040
// FUNCTION: ADVDRV 0x20618040
void FreeTriggers(void)
{
    Trigger* next;

    while (g_firstTrigger) {
        next = g_firstTrigger->next;
        ImportTable.api.link->memory_free((void**)&g_firstTrigger);
        g_firstTrigger = next;
    }
    g_lastTrigger = NULL;
    g_nextTrigger = NULL;
    g_triggerCount = 0;
}

// Returns zero at the end of the list. The target is NO_TARGET if the trigger
// has nothing to call. The previous value is stored in the operands.
// Original: ADVDRV.DLL 0x20618090
// FUNCTION: ADVDRV 0x20618090
int CheckNextTrigger(int* target)
{
    unsigned char* next;
    double value;
    double previous;
    int onTrue;
    int onFalse;
    int result;

    if (!g_nextTrigger) {
        g_nextTrigger = g_firstTrigger;
        return FALSE;
    }
    result = NO_TARGET;
    next = g_next;
    g_next = g_nextTrigger->condition;
    value = EvaluateNumber();
    switch (g_nextTrigger->kind) {
    case TRIGGER_CONDITION:
        onTrue = ReadInteger();
        onFalse = *(int*)g_next;
        result = value != 0.0 ? onTrue : onFalse;
        break;
    case TRIGGER_EDGE:
        onTrue = ReadInteger();
        onFalse = ReadInteger();
        previous = ReadDouble();
        if (value != 0.0 && previous == 0.0)
            result = onTrue;
        else if (value == 0.0 && previous != 0.0)
            result = onFalse;
        *(double*)(g_nextTrigger->operands + 2 * sizeof(int)) = value;
        break;
    case TRIGGER_CHANGE:
        onTrue = ReadInteger();
        previous = ReadDouble();
        if (previous != value)
            result = onTrue;
        *(double*)(g_nextTrigger->operands + sizeof(int)) = value;
        break;
    }
    g_next = next;
    g_nextTrigger = g_nextTrigger->next;
    *target = result;
    return TRUE;
}

// Removes the first trigger that calls the target.
// Original: ADVDRV.DLL 0x206181f0
// FUNCTION: ADVDRV 0x206181f0
void RemoveTrigger(int target)
{
    Trigger* trigger = g_firstTrigger;
    Trigger* previous = NULL;
    ConditionOperands* operands;

    while (trigger) {
        operands = (ConditionOperands*)trigger->operands;
        if (operands->targets[0] == target ||
            (trigger->kind != TRIGGER_CHANGE && operands->targets[1] == target)) {
            trigger = UnlinkTrigger(previous, trigger);
            if (!trigger)
                return;
        }
        previous = trigger;
        trigger = trigger->next;
    }
}

// Returns the trigger behind the removed one.
// Original: ADVDRV.DLL 0x20618230
// FUNCTION: ADVDRV 0x20618230
Trigger* UnlinkTrigger(Trigger* previous, Trigger* trigger)
{
    Trigger* next;

    --g_triggerCount;
    if (!previous) {
        if (!g_firstTrigger->next) {
            g_lastTrigger = NULL;
            g_nextTrigger = NULL;
        } else if (g_nextTrigger == g_firstTrigger) {
            g_nextTrigger = g_firstTrigger->next;
        }
        next = g_firstTrigger->next;
        ImportTable.api.link->memory_free((void**)&g_firstTrigger);
        g_firstTrigger = next;
        return next;
    }
    if (trigger == g_lastTrigger) {
        g_lastTrigger = previous;
        g_nextTrigger = g_firstTrigger;
    } else if (trigger == g_nextTrigger) {
        g_nextTrigger = trigger->next;
    }
    previous->next = trigger->next;
    ImportTable.api.link->memory_free((void**)&trigger);
    return previous->next;
}
