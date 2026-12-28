#ifndef COMBATFS_APPLICATION_STARTUP_INTERNAL_H
#define COMBATFS_APPLICATION_STARTUP_INTERNAL_H

#include <windows.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

int ApplicationStartupDialogCallback(void*);
int EstimateProcessorSpeed();

// Private four-word record passed to dialog 1. Field roles beyond callback
// and the final startup-state flag remain inferred from local accesses.
typedef struct ApplicationStartupDialogState ApplicationStartupDialogState;
struct ApplicationStartupDialogState
{
    DWORD unknown0;
    int (*callback)(void*);
    DWORD unknown8;
    BOOL starting;
};

typedef char VerifyApplicationStartupDialogState[
    sizeof(ApplicationStartupDialogState) == 16 &&
    offsetof(ApplicationStartupDialogState, callback) == 4 &&
    offsetof(ApplicationStartupDialogState, starting) == 12 ? 1 : -1];

#ifdef __cplusplus
}
#endif

#endif
