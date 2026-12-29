#ifndef CHAIN_ASYNC_CALLS_H
#define CHAIN_ASYNC_CALLS_H

#include "chains/event_chain.h"

// C interface of the asynchronous calls. The functions return 0 or -1.

#ifdef __cplusplus
extern "C" {
#endif

int StartAsyncDispatcher(void); // 0x206d1960
int StopAsyncDispatcher(void); // 0x206d1ae0
int CallAsync(EventHandler handler, unsigned value, unsigned data); // 0x206d1b10

#ifdef __cplusplus
}
#endif

#endif
