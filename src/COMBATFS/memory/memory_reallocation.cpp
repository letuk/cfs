#include "memory.h"
#include "application/application_state.h"
#include "application/events.h"

// Original: COMBATFS.EXE 0x0040e7a0
// FUNCTION: COMBATFS 0x0040e7a0
int ReallocateMemory(int policy, size_t size, void** block)
{
    void* original = *block;
    *block = HeapReAlloc(g_memoryHeap, 0, original, size);
    if (!*block) {
        if (policy == 4) {
            *block = original;
            return -1;
        }

        DispatchApplicationEvent(0x20012, 0);
        // Preserve the retail retry with the current output pointer. It may
        // still be null, or the event handler may have changed it.
        *block = HeapReAlloc(g_memoryHeap, 0, *block, size);
        if (!*block) {
            LoadStringA(g_instance, 9, g_sharedText, MAX_PATH);
            MessageBoxA(NULL, g_sharedText, NULL, MB_ICONSTOP);
            CloseApplication();
        }
    }
    return 0;
}
