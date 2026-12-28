#ifndef COMBATFS_RECORD_ARRAY_H
#define COMBATFS_RECORD_ARRAY_H

#include <windows.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// Verified C ABI: retail entry points receive this state as their first stack
// argument and use stdcall cleanup, not ECX/thiscall. Static instances contain
// seven DWORD-sized fields and are initialized directly in the data section.
// No constructor, destructor, inheritance or vtable is present in this ABI.
// Field and local function names below are reconstructed. FrontUI.pdb's FS6API
// table_enumerate_entry types independently verify the opaque pointer result
// and the callback's two void* arguments and void* result.
typedef struct RecordArray RecordArray;
struct RecordArray
{
    int count;               // +0x00
    int capacity;            // +0x04
    int growth;              // +0x08
    unsigned recordSize;     // +0x0c
    int iterationDepth;      // +0x10
    BOOL hasPendingRemovals; // +0x14
    void* records;           // +0x18
};

typedef void* (*RecordCallback)(void* record, void* context);

void* AppendRecord(RecordArray* array);
void RemoveRecord(RecordArray* array, void* record);
void ResetRecordCount(RecordArray* array);
void* FindRecord(RecordArray* array, int fieldOffset, const void* key,
                          unsigned keySize, BOOL indirect);
void* GetRecord(RecordArray* array, unsigned index);
void* VisitRecords(RecordArray* array, void* context, RecordCallback callback);
void* VisitRecordsReverse(RecordArray* array, void* context, RecordCallback callback);
void ReleaseRecordArray(RecordArray* array);
void ReleasePendingRecordRemovals();
int AppendRecordIndex(RecordArray* array);
void RemoveRecordIndex(RecordArray* array, int index);
int FindRecordIndex(RecordArray* array, int fieldOffset, const void* key,
                             unsigned keySize, BOOL indirect);

#ifdef __cplusplus
}
#endif

#endif
