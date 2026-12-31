#ifndef FACILITIES_PRIORITY_QUEUE_H
#define FACILITIES_PRIORITY_QUEUE_H

#include "module/imports.h"

// Binary heap of pointers with the smallest element first. The elements start at
// index 1: m_items points one element in front of the allocated memory. Retail
// inlines all members and has one copy of the recursive SiftDown. BOOSTER.DLL has the
// same class with another comparison.
template <class T> class PriorityQueue {
public:
    PriorityQueue(unsigned capacity, unsigned growth)
        : m_capacity(capacity), m_growth(growth), m_count(0), m_items(0), m_allocated(1), m_ownsItems(0)
    {
        ImportTable.api.link->memory_alloc(1, m_capacity * sizeof(T*), (void**)&m_items, 0);
        --m_items;
    }

    ~PriorityQueue()
    {
        if (Allocated()) {
            ++m_items;
            if (OwnsItems()) {
                while (m_count--)
                    delete (T*)m_items[m_count];
            }
            ImportTable.api.link->memory_free((void**)&m_items);
        }
    }

    void Insert(T* item)
    {
        if (m_count == m_capacity) {
            m_capacity += m_growth;
            ++m_items;
            ImportTable.api.link->memory_realloc(1, m_capacity * sizeof(T*), (void**)&m_items);
            --m_items;
        }
        unsigned index = ++m_count;
        while (index > 1) {
            unsigned parent = index / 2;
            T* other = (T*)m_items[parent];
            if (*item > *other)
                break;
            m_items[index] = other;
            index = parent;
        }
        m_items[index] = item;
    }

    T* RemoveFirst()
    {
        if (m_count == 0)
            return 0;
        T* first = (T*)m_items[1];
        m_items[1] = m_items[m_count];
        --m_count;
        SiftDown(1);
        return first;
    }

    char Allocated() const { return m_allocated; }
    char OwnsItems() const { return m_ownsItems; }
    void ReleaseItems()
    {
        // The bit field is signed and never 1. Retail makes the same comparison.
        if (m_allocated == 1)
            m_ownsItems = 0;
    }
    unsigned Count() const { return m_count; }

private:
    void SiftDown(unsigned index)
    {
        unsigned left = index << 1;
        unsigned right = index + index + 1;
        unsigned first;
        if (left <= m_count && *(T*)m_items[index] > *(T*)m_items[left])
            first = left;
        else
            first = index;
        if (right <= m_count && *(T*)m_items[first] > *(T*)m_items[right])
            first = right;
        if (first != index) {
            T* item = (T*)m_items[index];
            m_items[index] = m_items[first];
            m_items[first] = item;
            SiftDown(first);
        }
    }

    unsigned m_capacity; // +0x00
    unsigned m_growth; // +0x04
    unsigned m_count; // +0x08
    void** m_items; // +0x0c
    int m_allocated : 1; // +0x10
    int m_ownsItems : 1;
};

#endif
