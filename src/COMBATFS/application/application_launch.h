#ifndef COMBATFS_APPLICATION_LAUNCH_H
#define COMBATFS_APPLICATION_LAUNCH_H

#include <windows.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// Reconstructed names for the verified x86 WM_COPYDATA wire layout. This is
// an interprocess C ABI, not a C++ object. The last four bytes are opaque.
typedef struct ApplicationLaunchRequest ApplicationLaunchRequest;
struct ApplicationLaunchRequest
{
    DWORD operation;
    BOOL situationMissing;
    char situation[MAX_PATH];
    BYTE unknownTail[4];
};

typedef char VerifyApplicationLaunchRequest[
    sizeof(ApplicationLaunchRequest) == 0x110 &&
    offsetof(ApplicationLaunchRequest, situationMissing) == 4 &&
    offsetof(ApplicationLaunchRequest, situation) == 8 ? 1 : -1];

void SendApplicationLaunchRequest(HWND window);
void ReceiveApplicationLaunchRequest(HWND window, const COPYDATASTRUCT* data);

#ifdef __cplusplus
}
#endif

#endif
