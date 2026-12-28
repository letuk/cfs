#include "record_array.h"
#include "memory.h"
#include <string.h>

// The pending-removal queue is itself a record array using the same C ABI.
struct PendingRecordRemoval
{
    RecordArray* array;
    int index;
};

// Original: COMBATFS.EXE 0x0041c5b0 (static data)
// GLOBAL: COMBATFS 0x0041c5b0
RecordArray g_pendingRecordRemovals = {0, 0, 32, sizeof(PendingRecordRemoval), 0, FALSE, NULL};

// Original: COMBATFS.EXE 0x00412a20
// FUNCTION: COMBATFS 0x00412a20
void* AppendRecord(RecordArray* array)
{
    int index = AppendRecordIndex(array);
    memset((char*)array->records + index * array->recordSize, 0, array->recordSize);
    return (char*)array->records + index * array->recordSize;
}

// Original: COMBATFS.EXE 0x00412a60
// FUNCTION: COMBATFS 0x00412a60
void RemoveRecord(RecordArray* array, void* record)
{
    RemoveRecordIndex(array, ((char*)record - (char*)array->records) / array->recordSize);
}

// Original: COMBATFS.EXE 0x00412a80
// FUNCTION: COMBATFS 0x00412a80
void ResetRecordCount(RecordArray* array)
{
    array->count = 0;
}

// Original: COMBATFS.EXE 0x00412a90
// FUNCTION: COMBATFS 0x00412a90
void* FindRecord(RecordArray* array, int fieldOffset, const void* key,
                          unsigned keySize, BOOL indirect)
{
    int index = FindRecordIndex(array, fieldOffset, key, keySize, indirect);
    if (index == -1)
        return NULL;
    return (char*)array->records + array->recordSize * index;
}

// Original: COMBATFS.EXE 0x00412ad0
// FUNCTION: COMBATFS 0x00412ad0
void* GetRecord(RecordArray* array, unsigned index)
{
    if (index >= (unsigned)array->count)
        return NULL;
    return (char*)array->records + array->recordSize * index;
}

// Original: COMBATFS.EXE 0x00412af0
// FUNCTION: COMBATFS 0x00412af0
void* VisitRecords(RecordArray* array, void* context, RecordCallback callback)
{
    void* result = NULL;
    ++array->iterationDepth;
    for (unsigned index = 0; index < (unsigned)array->count; ++index) {
        result = callback((char*)array->records + index * array->recordSize, context);
        if (result != 0)
            break;
    }
    --array->iterationDepth;
    if (array->hasPendingRemovals) {
        for (int pending = g_pendingRecordRemovals.count; pending != 0; --pending) {
            PendingRecordRemoval* removals = (PendingRecordRemoval*)g_pendingRecordRemovals.records;
            if (removals[pending - 1].array == array) {
                RemoveRecordIndex(array, removals[pending - 1].index);
                RemoveRecordIndex(&g_pendingRecordRemovals, pending - 1);
            }
        }
        array->hasPendingRemovals = FALSE;
    }
    return result;
}

// Original: COMBATFS.EXE 0x00412b90
// FUNCTION: COMBATFS 0x00412b90
void* VisitRecordsReverse(RecordArray* array, void* context, RecordCallback callback)
{
    void* result = NULL;
    ++array->iterationDepth;
    for (unsigned index = 0; index < (unsigned)array->count; ++index) {
        result = callback((char*)array->records + (array->count - index - 1) * array->recordSize,
                          context);
        if (result != 0)
            break;
    }
    --array->iterationDepth;
    if (array->hasPendingRemovals) {
        for (int pending = g_pendingRecordRemovals.count; pending != 0; --pending) {
            PendingRecordRemoval* removals = (PendingRecordRemoval*)g_pendingRecordRemovals.records;
            if (removals[pending - 1].array == array) {
                RemoveRecordIndex(array, removals[pending - 1].index);
                RemoveRecordIndex(&g_pendingRecordRemovals, pending - 1);
            }
        }
        array->hasPendingRemovals = FALSE;
    }
    return result;
}

// Original: COMBATFS.EXE 0x00412c30
// FUNCTION: COMBATFS 0x00412c30
void ReleaseRecordArray(RecordArray* array)
{
    if (array->records)
        FreeMemory(&array->records);
    array->count = 0;
    array->capacity = 0;
}

// Original: COMBATFS.EXE 0x00412c60
// FUNCTION: COMBATFS 0x00412c60
void ReleasePendingRecordRemovals()
{
    ReleaseRecordArray(&g_pendingRecordRemovals);
}

// Original: COMBATFS.EXE 0x00412c70
// FUNCTION: COMBATFS 0x00412c70
int AppendRecordIndex(RecordArray* array)
{
    if (array->count == array->capacity) {
        array->capacity += array->growth;
        if (array->count == 0)
            AllocateMemory(1, array->recordSize * array->capacity, &array->records, FALSE);
        else
            ReallocateMemory(1, array->recordSize * array->capacity, &array->records);
    }
    ++array->count;
    return array->count - 1;
}

// Original: COMBATFS.EXE 0x00412cd0
// FUNCTION: COMBATFS 0x00412cd0
void RemoveRecordIndex(RecordArray* array, int index)
{
    if (array->iterationDepth) {
        array->hasPendingRemovals = TRUE;
        PendingRecordRemoval* removal = (PendingRecordRemoval*)AppendRecord(&g_pendingRecordRemovals);
        removal->array = array;
        removal->index = index;
        return;
    }
    --array->count;
    if (index < array->count) {
        memcpy((char*)array->records + index * array->recordSize,
               (char*)array->records + (index + 1) * array->recordSize,
               (array->count - index) * array->recordSize);
    }
}

// Original: COMBATFS.EXE 0x00412d40
// FUNCTION: COMBATFS 0x00412d40
int FindRecordIndex(RecordArray* array, int fieldOffset, const void* key,
                             unsigned keySize, BOOL indirect)
{
    char* field = (char*)array->records + fieldOffset;
    for (int index = 0; index < array->count; ++index) {
        if (indirect) {
            if (memcmp(*(const void**)field, *(const void* const*)key, keySize) == 0)
                return index;
        }
        else if (memcmp(field, key, keySize) == 0)
            return index;
        field += array->recordSize;
    }
    return -1;
}
