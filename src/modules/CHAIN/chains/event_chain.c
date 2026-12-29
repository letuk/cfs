#include <string.h>
#include "async/async_calls.h"
#include "chains/event_chain.h"
#include "module/imports.h"

#define CHAIN_GROWTH 10

// EventLink::flags
#define LINK_REMOVED 1 // Removed while the chain was running, not called any more.
#define LINK_CONTEXT 2 // The handler takes the two context values.

typedef struct EventLink {
    EventHandler handler; // A ContextEventHandler with LINK_CONTEXT.
    unsigned flags;
    unsigned context;
    unsigned contextData;
} EventLink;
typedef char CheckEventLink[sizeof(EventLink) == 0x10 ? 1 : -1];

// Allocated with room for capacity links. Handlers may post to their own chain,
// so running counts the nested calls.
typedef struct EventChain {
    unsigned running;
    unsigned count;
    unsigned capacity;
    int hasRemovedLinks;
    EventLink links[1];
} EventChain;
typedef char CheckEventChain[offsetof(EventChain, links) == 0x10 ? 1 : -1];

#define CHAIN_SIZE(capacity) (offsetof(EventChain, links) + (capacity) * sizeof(EventLink))

static int AddLink(EventChain** chain, EventHandler handler, int hasContext, unsigned context, unsigned contextData);
static int RemoveLink(EventChain** chain, EventHandler handler, int hasContext, unsigned context, unsigned contextData);
static void RunChain(EventChain** chain, unsigned value, unsigned data);
static int DeleteRemovedLinks(void);
static EventChain** GetChain(unsigned chain);

// GLOBAL: CHAIN 0x206d3050
static EventChain* g_chains[CHAIN_COUNT];

// GLOBAL: CHAIN 0x206d30e4
static int g_hasRemovedLinks;

// Original: CHAIN.DLL 0x206d1020
// FUNCTION: CHAIN 0x206d1020
void ModuleInit(void)
{
    memset(g_chains, 0, sizeof(g_chains));
    StartAsyncDispatcher();
}

// Original: CHAIN.DLL 0x206d1040
// FUNCTION: CHAIN 0x206d1040
void ModuleDeinit(void)
{
    unsigned i;

    for (i = 0; i < CHAIN_COUNT; ++i) {
        if (g_chains[i])
            ImportTable.api.link->memory_free((void**)&g_chains[i]);
    }
    StopAsyncDispatcher();
}

// Original: CHAIN.DLL 0x206d1070
// FUNCTION: CHAIN 0x206d1070
int AddEventHandler(unsigned chain, EventHandler handler)
{
    EventChain** list = GetChain(chain);

    return AddLink(list, handler, FALSE, 0, 0);
}

// Original: CHAIN.DLL 0x206d1090
// FUNCTION: CHAIN 0x206d1090
int AddContextEventHandler(unsigned chain, ContextEventHandler handler, unsigned context, unsigned contextData)
{
    EventChain** list = GetChain(chain);

    return AddLink(list, (EventHandler)handler, TRUE, context, contextData);
}

// Original: CHAIN.DLL 0x206d10c0
// FUNCTION: CHAIN 0x206d10c0
int RemoveContextEventHandler(unsigned chain, ContextEventHandler handler, unsigned context, unsigned contextData)
{
    EventChain** list = GetChain(chain);

    return RemoveLink(list, (EventHandler)handler, TRUE, context, contextData);
}

// Returns 0, or -1 without a chain or memory.
// Original: CHAIN.DLL 0x206d10f0
// FUNCTION: CHAIN 0x206d10f0
static int AddLink(EventChain** chain, EventHandler handler, int hasContext, unsigned context, unsigned contextData)
{
    EventChain* list;

    if (!chain)
        return -1;
    if (!*chain) {
        if (ImportTable.api.link->memory_alloc(1, CHAIN_SIZE(CHAIN_GROWTH), (void**)chain, 1) != 0)
            return -1;
        (*chain)->count = 0;
        (*chain)->hasRemovedLinks = FALSE;
        (*chain)->capacity = CHAIN_GROWTH;
    }
    list = *chain;
    if (list->count >= list->capacity) {
        if (ImportTable.api.link->memory_realloc(1, CHAIN_SIZE(list->capacity + CHAIN_GROWTH), (void**)chain) != 0)
            return -1;
        list = *chain;
        list->capacity += CHAIN_GROWTH;
    }
    list->links[list->count].handler = handler;
    list->links[list->count].flags = 0;
    if (hasContext)
        list->links[list->count].flags |= LINK_CONTEXT;
    list->links[list->count].context = context;
    list->links[list->count].contextData = contextData;
    ++list->count;
    return 0;
}

// Original: CHAIN.DLL 0x206d11e0
// FUNCTION: CHAIN 0x206d11e0
int RemoveEventHandler(unsigned chain, EventHandler handler)
{
    EventChain** list = GetChain(chain);

    return RemoveLink(list, handler, FALSE, 0, 0);
}

// Returns 0, or -1 if the handler is not in the chain. A chain that never had a
// handler is a null pointer, which this function does not check.
// Original: CHAIN.DLL 0x206d1200
// FUNCTION: CHAIN 0x206d1200
static int RemoveLink(EventChain** chain, EventHandler handler, int hasContext, unsigned context, unsigned contextData)
{
    EventChain* list = *chain;
    unsigned count = list->count;
    unsigned i;

    for (i = 0; i < count; ++i) {
        if (hasContext && (list->links[i].context != context || list->links[i].contextData != contextData))
            continue;
        if (list->links[i].handler == handler && !(list->links[i].flags & LINK_REMOVED)) {
            if (list->running > 0) {
                list->links[i].flags |= LINK_REMOVED;
                list->hasRemovedLinks = TRUE;
                g_hasRemovedLinks = TRUE;
            } else {
                if ((count - i - 1) * sizeof(EventLink) != 0)
                    ImportTable.api.link->memory_copy(&list->links[i], &list->links[i + 1], (count - i - 1) * sizeof(EventLink));
                list->links[count - 1].handler = 0;
                list->links[count - 1].flags = 0;
                list->links[count - 1].context = 0;
                list->links[count - 1].contextData = 0;
                --list->count;
            }
            break;
        }
    }
    return i < count ? 0 : -1;
}

// Original: CHAIN.DLL 0x206d12e0
// FUNCTION: CHAIN 0x206d12e0
void PostEvent(unsigned chain, unsigned value, unsigned data)
{
    EventChain** list = GetChain(chain);

    RunChain(list, value, data);
}

// Handlers can add links, which can move the chain, and remove links.
// Original: CHAIN.DLL 0x206d1300
// FUNCTION: CHAIN 0x206d1300
static void RunChain(EventChain** chain, unsigned value, unsigned data)
{
    unsigned i;

    if (*chain && (*chain)->count) {
        ++(*chain)->running;
        for (i = 0; i < (*chain)->count; ++i) {
            EventLink* link = &(*chain)->links[i];

            if (!(link->flags & LINK_REMOVED)) {
                if (link->flags & LINK_CONTEXT)
                    ((ContextEventHandler)link->handler)(value, data, link->context, link->contextData);
                else
                    link->handler(value, data);
            }
        }
        --(*chain)->running;
        if (g_hasRemovedLinks && DeleteRemovedLinks())
            g_hasRemovedLinks = FALSE;
    }
}

// Returns zero if a chain is still running and keeps its removed links.
// Original: CHAIN.DLL 0x206d1390
// FUNCTION: CHAIN 0x206d1390
static int DeleteRemovedLinks(void)
{
    int complete = TRUE;
    int chain;

    for (chain = 0; chain < CHAIN_COUNT; ++chain) {
        EventChain* list = g_chains[chain];

        if (list && list->count && list->hasRemovedLinks) {
            if (list->running > 0) {
                complete = FALSE;
            } else {
                int count = list->count;
                int i;

                for (i = 0; i < count; ++i) {
                    if (list->links[i].flags & LINK_REMOVED) {
                        if ((list->count - i - 1) * sizeof(EventLink) != 0)
                            ImportTable.api.link->memory_copy(&list->links[i], &list->links[i + 1], (list->count - i - 1) * sizeof(EventLink));
                        list->links[list->count - 1].handler = 0;
                        list->links[list->count - 1].flags = 0;
                        list->links[list->count - 1].context = 0;
                        list->links[list->count - 1].contextData = 0;
                        --list->count;
                        --count;
                        --i;
                    }
                }
                list->hasRemovedLinks = FALSE;
            }
        }
    }
    return complete;
}

// The number is not checked.
// Original: CHAIN.DLL 0x206d14c0
// FUNCTION: CHAIN 0x206d14c0
static EventChain** GetChain(unsigned chain)
{
    return &g_chains[chain];
}
