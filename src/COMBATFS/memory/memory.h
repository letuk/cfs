#ifndef COMBATFS_MEMORY_H
#define COMBATFS_MEMORY_H

#include <windows.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// Reconstructed names for the verified x86 stdcall subsystem interface.
typedef int (*MemoryComparator)(const void*, const void*);

extern HANDLE g_memoryHeap;

int CreateMemoryHeap(HANDLE* heap);
int DestroyMemoryHeap(HANDLE* heap);
int AllocateMemory(int policy, size_t size, void** block, BOOL zeroInitialize);
int ReallocateMemory(int policy, size_t size, void** block);
void ExchangeMemoryBlocks(void* first, void* second, size_t size);
int FreeMemory(void** block);
unsigned long FillMemoryBlock(void* destination, unsigned char value, unsigned long size);
int MoveMemoryBlock(void* destination, const void* source, size_t size);
int CompareMemoryBlocks(const void* first, const void* second, size_t size);
int __cdecl CompareMemoryElements(const void* first, const void* second);
void SortMemory(void* base, size_t count, size_t size, MemoryComparator compare);
void* SearchMemory(const void* key, const void* base, size_t count,
                            size_t size, MemoryComparator compare);
BOOL ValidateMemoryHeaps();
int InitializeMemory();
int TerminateMemory();
ULONG GetMemorySize(int policy, ULONG* size);
ULONG SetMemorySize(int policy, ULONG size);

#ifdef __cplusplus
}
#endif

#endif
