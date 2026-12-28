#include "memory.h"
#include "application/application_state.h"
#include "application/events.h"
#include <stdlib.h>
#include <string.h>

// Shared by sort/search in the original; concurrent or nested calls overwrite it.
// GLOBAL: COMBATFS 0x0041e398
MemoryComparator g_memoryComparator = NULL;

// Reconstructed names. This subsystem uses a C-style stdcall interface:
// callers pass output pointers, and each callee removes its stack arguments.

// Original: COMBATFS.EXE 0x0040e6b0
// FUNCTION: COMBATFS 0x0040e6b0
int CreateMemoryHeap(HANDLE* heap)
{
    *heap = HeapCreate(0, 0x800000, 0);
    return *heap ? 0 : -1;
}

// Original: COMBATFS.EXE 0x0040e6d0
// FUNCTION: COMBATFS 0x0040e6d0
int DestroyMemoryHeap(HANDLE* heap)
{
    if (!HeapDestroy(*heap))
        return -1;
    *heap = NULL;
    return 0;
}

// Original: COMBATFS.EXE 0x0040e700
// FUNCTION: COMBATFS 0x0040e700
int AllocateMemory(int policy, size_t size, void** block, BOOL zeroInitialize)
{
    DWORD flags = 0;
    if (zeroInitialize)
        flags = HEAP_ZERO_MEMORY;
    *block = HeapAlloc(g_memoryHeap, flags, size);
    if (!*block) {
        if (policy == 4)
            return -1;

        DispatchApplicationEvent(0x20012, 0);
        *block = HeapAlloc(g_memoryHeap, flags, size);
        if (!*block) {
            LoadStringA(g_instance, 9, g_sharedText, MAX_PATH);
            MessageBoxA(NULL, g_sharedText, NULL, MB_ICONSTOP);
            ExitProcess(0);
        }
    }
    return 0;
}

// Original: COMBATFS.EXE 0x0040e840
// FUNCTION: COMBATFS 0x0040e840
int FreeMemory(void** block)
{
    if (*block) {
        HeapFree(g_memoryHeap, 0, *block);
        *block = NULL;
    }
    return 0;
}

// Original: COMBATFS.EXE 0x0040e870
// FUNCTION: COMBATFS 0x0040e870
unsigned long FillMemoryBlock(void* destination, unsigned char value, unsigned long size)
{
    memset(destination, value, size);
    return 0;
}

// Original: COMBATFS.EXE 0x0040e8b0
// FUNCTION: COMBATFS 0x0040e8b0
int MoveMemoryBlock(void* destination, const void* source, size_t size)
{
    memmove(destination, source, size);
    return 0;
}

// Original: COMBATFS.EXE 0x0040e8d0
// FUNCTION: COMBATFS 0x0040e8d0
int CompareMemoryBlocks(const void* first, const void* second, size_t size)
{
    return memcmp(first, second, size);
}

// Original: COMBATFS.EXE 0x0040e920
// FUNCTION: COMBATFS 0x0040e920
int __cdecl CompareMemoryElements(const void* first, const void* second)
{
    return g_memoryComparator(first, second);
}

// Original: COMBATFS.EXE 0x0040e940
// FUNCTION: COMBATFS 0x0040e940
void ExchangeMemoryBlocks(void* first, void* second, size_t size)
{
    void* temporary;
    AllocateMemory(1, size, &temporary, FALSE);
    MoveMemoryBlock(temporary, first, size);
    MoveMemoryBlock(first, second, size);
    MoveMemoryBlock(second, temporary, size);
    FreeMemory(&temporary);
}

// Original: COMBATFS.EXE 0x0040e8f0
// FUNCTION: COMBATFS 0x0040e8f0
void SortMemory(void* base, size_t count, size_t size, MemoryComparator compare)
{
    g_memoryComparator = compare;
    qsort(base, count, size, CompareMemoryElements);
}

// Original: COMBATFS.EXE 0x0040e990
// FUNCTION: COMBATFS 0x0040e990
void* SearchMemory(const void* key, const void* base, size_t count,
                            size_t size, MemoryComparator compare)
{
    g_memoryComparator = compare;
    return bsearch(key, base, count, size, CompareMemoryElements);
}

// Original: COMBATFS.EXE 0x0040e9c0
// FUNCTION: COMBATFS 0x0040e9c0
BOOL ValidateMemoryHeaps()
{
    HANDLE heaps[20];
    BOOL valid = TRUE;
    // Preserve the retail fixed capacity and unchecked returned count.
    int count = GetProcessHeaps(20, heaps);
    for (int i = 0; i < count; ++i) {
        if (!HeapValidate(heaps[i], 0, NULL))
            valid = FALSE;
    }
    return valid;
}

// Original: COMBATFS.EXE 0x0040ea10
// FUNCTION: COMBATFS 0x0040ea10
int InitializeMemory()
{
    return CreateMemoryHeap(&g_memoryHeap);
}

// Original: COMBATFS.EXE 0x0040ea20
// FUNCTION: COMBATFS 0x0040ea20
int TerminateMemory()
{
    return DestroyMemoryHeap(&g_memoryHeap);
}

// Original: COMBATFS.EXE 0x00415f10 (memory_size_get and memory_size_set)
// Neither memory size provider is supported. The retail linker folded both
// bodies with the identical DirectPlay lobby stub in directplay.cpp.
// FUNCTION: COMBATFS 0x00415f10
ULONG GetMemorySize(int policy, ULONG* size)
{
    return (ULONG)-1;
}

// Original: COMBATFS.EXE 0x00415f10 (shared with GetMemorySize and ConnectPlayLobby)
ULONG SetMemorySize(int policy, ULONG size)
{
    return (ULONG)-1;
}
