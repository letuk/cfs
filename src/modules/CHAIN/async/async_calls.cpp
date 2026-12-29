#include "async/async_calls.h"
#include "async/async_dispatcher.h"

static void OnNotification(unsigned notification, unsigned data);

// GLOBAL: CHAIN 0x206d30e8
static AsyncDispatcher* g_dispatcher;

// Protects g_dispatcher.
// GLOBAL: CHAIN 0x206d30ec
static CriticalSection* g_dispatcherSection;

// Original: CHAIN.DLL 0x206d1960
// FUNCTION: CHAIN 0x206d1960
int StartAsyncDispatcher(void)
{
    if (!g_dispatcher && !g_dispatcherSection) {
        g_dispatcherSection = new CriticalSection;
        g_dispatcher = new AsyncDispatcher;
        AddEventHandler(CHAIN_NOTIFICATION, OnNotification);
        if (g_dispatcher && g_dispatcherSection)
            return 0;
    }
    return -1;
}

// Original: CHAIN.DLL 0x206d1a40
// FUNCTION: CHAIN 0x206d1a40
static void OnNotification(unsigned notification, unsigned data)
{
    if (notification == NOTIFY_SHUTDOWN && g_dispatcherSection && g_dispatcher) {
        Lock<CriticalSection> lock(g_dispatcherSection);

        delete g_dispatcher;
        g_dispatcher = NULL;
    }
}

// Original: CHAIN.DLL 0x206d1ae0
// FUNCTION: CHAIN 0x206d1ae0
int StopAsyncDispatcher(void)
{
    if (g_dispatcherSection) {
        delete g_dispatcherSection;
        g_dispatcherSection = NULL;
    }
    return 0;
}

// Original: CHAIN.DLL 0x206d1b10
// FUNCTION: CHAIN 0x206d1b10
int CallAsync(EventHandler handler, unsigned value, unsigned data)
{
    Lock<CriticalSection> lock(g_dispatcherSection);

    if (g_dispatcher) {
        AsyncRequest request;

        request.handler = handler;
        request.value = value;
        request.data = data;
        return g_dispatcher->Post(request) ? 0 : -1;
    }
    return -1;
}
