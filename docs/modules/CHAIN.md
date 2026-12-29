# CHAIN event module

CHAIN.DLL distributes events between the modules. A module adds handlers to numbered chains,
and whoever posts to a chain calls all of them. A second part calls a handler on a thread of
its own. The retail module is an x86 PE DLL based at `0x206d0000` with module ID 4 and the
priority 0xe0000000. Its COFF timestamp is 1998-10-02 22:23:44 UTC. It exports the 24-byte
`ImportTable` (0x206d3000) and the 48-byte `Linkage` (0x206d3018). Its only resource is the
version block. It imports FS6API for memory, and GLOBAL without using it.

| Offset | `Linkage` | Purpose |
| --- | --- | --- |
| +0x18, +0x1c | `AddEventHandler`, `RemoveEventHandler` | Handler with the two values of the event |
| +0x20 | `PostEvent` | Calls the handlers of a chain in the order in which they were added |
| +0x24, +0x28 | `AddContextEventHandler`, `RemoveContextEventHandler` | Handler that also gets two values of its owner |
| +0x2c | `CallAsync` | Calls a handler on the thread of the module |

[events.h](../../src/modules/MAIN/module/events.h) of MAIN lists the known chains and notifications.

## Event chains

There are 37 chains. Each one is an array that grows by ten links and that the first handler
creates. Handlers may post, add and remove while their chain is running. A link removed in the
meantime is only marked. `PostEvent` deletes the marked links once no affected chain is running.

## Asynchronous calls

`AsyncDispatcher` owns a semaphore, a queue and a thread that calls the queued handlers one
after the other. `ModuleInit` creates it. The notification 0x37 (shutdown) on chain 20 deletes it.
From then on `CallAsync` returns -1.

## Current comparison

The report of 2026-12-29 covers all 30 functions with 100%. The other known entries are the import
jumps and the exception handling stubs from 0x206d1bf0. `compare_bytes.py` finds 13 functions with
identical bytes. The others differ in addresses: the import slots have another order, and the
function named below moves its neighbors.

Evidence for the source structure:

- `StartAsyncDispatcher` has no change of the exception state around its call of
  `AddEventHandler`. With `/GX` this needs an `extern "C"` function, so the event chains are C and
  the asynchronous calls C++.
- The queue and lock functions 0x206d1720-0x206d1950 come after `AsyncDispatcher::Post` and before
  `StartAsyncDispatcher`. VC5 places instantiated template members at the end of their unit.
  The queue and the lock are therefore templates, and the C interface is a unit of its own.
- `List<AsyncRequest>::~List` is the only function out of order. Retail has it after `GetCount`, this
  build before `~ThreadQueue`. A list as a member, a list nested in the queue and other positions
  of the definition do not change this.

## Retail defects

The reconstruction keeps them.

- `ThreadQueue::GetCount` returns only 0 or 1. The limit of 0x1000 requests in `Post` never applies.
- `RemoveLink` reads through a null pointer if the chain never had a handler.
- Chain numbers are not checked.
- `CallAsync` does not check the critical section, which `ModuleDeinit` deletes.
