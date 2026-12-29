#include "async/async_dispatcher.h"

// Original: CHAIN.DLL 0x206d14d0
// FUNCTION: CHAIN 0x206d14d0
AsyncDispatcher::AsyncDispatcher() : m_requests(0, MAX_ASYNC_REQUESTS)
{
    m_stop = FALSE;
    m_thread.Start(ThreadMain, this, 0x400);
}

// Original: CHAIN.DLL 0x206d1590
// FUNCTION: CHAIN 0x206d1590
AsyncDispatcher::~AsyncDispatcher()
{
    m_stop = TRUE;
    m_requests.Release();
    m_thread.Wait();
}

// Original: CHAIN.DLL 0x206d1650
// FUNCTION: CHAIN 0x206d1650
DWORD WINAPI AsyncDispatcher::ThreadMain(void* dispatcher)
{
    return ((AsyncDispatcher*)dispatcher)->Run();
}

// Original: CHAIN.DLL 0x206d1660
// FUNCTION: CHAIN 0x206d1660
BOOL AsyncDispatcher::Run()
{
    while (TRUE) {
        if (m_requests.Wait()) {
            if (m_stop)
                return TRUE;

            AsyncRequest request = { NULL, 0, 0 };
            m_queue.RemoveFirst(&request);
            request.handler(request.value, request.data);
        } else {
            return FALSE;
        }
    }
}

// Original: CHAIN.DLL 0x206d16d0
// FUNCTION: CHAIN 0x206d16d0
BOOL AsyncDispatcher::Post(const AsyncRequest& request)
{
    if (m_queue.GetCount() >= MAX_ASYNC_REQUESTS)
        return FALSE;
    if (!m_queue.Append(request))
        return FALSE;
    m_requests.Release();
    return TRUE;
}

// The template members are instantiated at the end of this unit.

// TEMPLATE: CHAIN 0x206d1720
// ThreadQueue<AsyncRequest>::~ThreadQueue<AsyncRequest>

// TEMPLATE: CHAIN 0x206d1790
// ThreadQueue<AsyncRequest>::Append

// TEMPLATE: CHAIN 0x206d1840
// ThreadQueue<AsyncRequest>::RemoveFirst

// TEMPLATE: CHAIN 0x206d18f0
// ThreadQueue<AsyncRequest>::GetCount

// TEMPLATE: CHAIN 0x206d1920
// List<AsyncRequest>::~List<AsyncRequest>

// TEMPLATE: CHAIN 0x206d1950
// Lock<CriticalSection>::~Lock<CriticalSection>
