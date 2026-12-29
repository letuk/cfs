#ifndef CHAIN_ASYNC_DISPATCHER_H
#define CHAIN_ASYNC_DISPATCHER_H

#include "async/thread_queue.h"
#include "chains/event_chain.h"

#define MAX_ASYNC_REQUESTS 0x1000

struct AsyncRequest {
    EventHandler handler;
    unsigned value;
    unsigned data;
};

typedef char CheckRequestQueue[sizeof(ThreadQueue<AsyncRequest>) == 0x24 ? 1 : -1];

// Calls handlers one after the other on a thread of its own.
class AsyncDispatcher {
public:
    AsyncDispatcher(); // 0x206d14d0
    ~AsyncDispatcher(); // 0x206d1590
    BOOL Post(const AsyncRequest& request); // 0x206d16d0

private:
    static DWORD WINAPI ThreadMain(void* dispatcher); // 0x206d1650
    BOOL Run(); // 0x206d1660

    Semaphore m_requests; // Counts the queued requests.
    ThreadQueue<AsyncRequest> m_queue; // +0x04
    BOOL m_stop; // +0x28
    Thread m_thread; // +0x2c
};
typedef char CheckAsyncDispatcher[sizeof(AsyncDispatcher) == 0x34 ? 1 : -1];

#endif
