#ifndef FACILITIES_RECORD_ARRAY_H
#define FACILITIES_RECORD_ARRAY_H

// FS6API table layout, as in COMBATFS/memory/record_array.h.
typedef struct RecordArray {
    int count;
    int capacity;
    int growth;
    unsigned recordSize;
    int iterationDepth;
    int hasPendingRemovals;
    void* records;
} RecordArray;

#endif
