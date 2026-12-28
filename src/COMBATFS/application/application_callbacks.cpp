#include "application_callbacks.h"

// Original: COMBATFS.EXE 0x004098d0
// FUNCTION: COMBATFS 0x004098d0
BOOL OpenApplicationInterface(FS6LINK* linkage)
{
    // The exported module interface has the verified FS6LINK common prefix.
    ApplicationLinkagePrefix* application = (ApplicationLinkagePrefix*)linkage;
    g_applicationFrameHandler = application->frame;
    g_applicationEventHandler = application->event;
    g_applicationTimerHandler = application->timer;
    g_applicationStartupHandler = application->startup;
    g_applicationCloseHandler = application->close;
    g_applicationDetailHandler = application->detail;
    return TRUE;
}

// Original: COMBATFS.EXE 0x00409920
// FUNCTION: COMBATFS 0x00409920
BOOL CloseApplicationInterface()
{
    // Retail's interface close is a no-op; it does not clear the callbacks.
    return TRUE;
}
