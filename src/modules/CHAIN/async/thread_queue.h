#ifndef CHAIN_THREAD_QUEUE_H
#define CHAIN_THREAD_QUEUE_H

#include "async/synchronization.h"

// Singly linked list that owns its nodes.
template <class T>
class List {
public:
    List() : m_first(NULL), m_last(NULL), m_count(0) {}
    ~List();
    void Clear()
    {
        while (m_first) {
            Node* node = m_first;
            m_first = node->next;
            delete node;
        }
        m_last = NULL;
        m_count = 0;
    }

protected:
    struct Node {
        Node(const T& value) : item(value), next(NULL) {}

        T item;
        Node* next;
    };

    Node* m_first;
    Node* m_last;
    unsigned m_count;
};

// Original: CHAIN.DLL 0x206d1920
template <class T>
inline List<T>::~List()
{
    Clear();
}

// First in, first out queue for several threads.
template <class T>
class ThreadQueue : public List<T> {
public:
    ~ThreadQueue();
    BOOL Append(const T& item);
    BOOL RemoveFirst(T* item);
    unsigned GetCount();

private:
    CriticalSection m_section;
};

// Original: CHAIN.DLL 0x206d1720
template <class T>
inline ThreadQueue<T>::~ThreadQueue()
{
}

// Original: CHAIN.DLL 0x206d1790
template <class T>
BOOL ThreadQueue<T>::Append(const T& item)
{
    Lock<CriticalSection> lock(&m_section);
    Node* last = m_last;

    m_last = new Node(item);
    if (!last)
        m_first = m_last;
    else
        last->next = m_last;
    ++m_count;
    return TRUE;
}

// Original: CHAIN.DLL 0x206d1840
template <class T>
BOOL ThreadQueue<T>::RemoveFirst(T* item)
{
    Lock<CriticalSection> lock(&m_section);
    BOOL found;

    if (m_count) {
        Node* node;

        *item = m_first->item;
        node = m_first;
        m_first = node->next;
        delete node;
        if (!m_first)
            m_last = NULL;
        --m_count;
        found = TRUE;
    } else {
        found = FALSE;
    }
    return found;
}

// Returns only whether there are items, so that the limit in AsyncDispatcher::Post
// never applies.
// Original: CHAIN.DLL 0x206d18f0
template <class T>
unsigned ThreadQueue<T>::GetCount()
{
    Lock<CriticalSection> lock(&m_section);

    return m_count != 0;
}

#endif
