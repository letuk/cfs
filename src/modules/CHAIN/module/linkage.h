#ifndef CHAIN_LINKAGE_H
#define CHAIN_LINKAGE_H

#include <fs6/fs6link.h>
#include "async/async_calls.h"
#include "chains/event_chain.h"

typedef struct ChainLinkage {
    FS6LINK header;
    int (*add)(unsigned chain, EventHandler handler); // +0x18
    int (*remove)(unsigned chain, EventHandler handler); // +0x1c
    void (*post)(unsigned chain, unsigned value, unsigned data); // +0x20
    int (*addWithContext)(unsigned chain, ContextEventHandler handler, unsigned context, unsigned contextData); // +0x24
    int (*removeWithContext)(unsigned chain, ContextEventHandler handler, unsigned context, unsigned contextData); // +0x28
    int (*callAsync)(EventHandler handler, unsigned value, unsigned data); // +0x2c
} ChainLinkage;
typedef char CheckChainLinkage[sizeof(ChainLinkage) == 0x30 ? 1 : -1];

extern __declspec(dllexport) ChainLinkage Linkage;

#endif
