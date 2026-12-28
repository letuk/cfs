#ifndef COMBATFS_APPLICATION_CALLBACKS_H
#define COMBATFS_APPLICATION_CALLBACKS_H

#include "modules/modules.h"
#include "application_loop.h"
#include "application_timer.h"
#include "application_startup.h"
#include "events.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*ApplicationCloseHandler)();
extern ApplicationCloseHandler g_applicationCloseHandler;

// Reconstructed prefix of the application-specific Linkage C interface.
// Only fields read by 0x004098d0 are named. This is the verified accessible
// prefix, not a claim that the original complete object ended at byte 0x88.
typedef struct ApplicationLinkagePrefix ApplicationLinkagePrefix;
struct ApplicationLinkagePrefix
{
    FS6LINK linkage;
    ApplicationFrameHandler frame;
    DWORD unknown1c;
    ApplicationEventHandler event;
    ApplicationTimerHandler timer;
    ApplicationStartupHandler startup;
    ApplicationCloseHandler close;
    BYTE unknown30[0x54];
    ApplicationDetailHandler detail;
};

typedef char VerifyApplicationLinkagePrefix[
    sizeof(FS6LINK) == 24 && sizeof(ApplicationLinkagePrefix) == 0x88 &&
    offsetof(ApplicationLinkagePrefix, frame) == 0x18 &&
    offsetof(ApplicationLinkagePrefix, event) == 0x20 &&
    offsetof(ApplicationLinkagePrefix, timer) == 0x24 &&
    offsetof(ApplicationLinkagePrefix, startup) == 0x28 &&
    offsetof(ApplicationLinkagePrefix, close) == 0x2c &&
    offsetof(ApplicationLinkagePrefix, detail) == 0x84 ? 1 : -1];

BOOL OpenApplicationInterface(FS6LINK* linkage);
BOOL CloseApplicationInterface();

#ifdef __cplusplus
}
#endif

#endif
