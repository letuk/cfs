#ifndef CHAIN_SYNCHRONIZATION_H
#define CHAIN_SYNCHRONIZATION_H

#include <windows.h>

class CriticalSection {
public:
    CriticalSection() { InitializeCriticalSection(&m_section); }
    ~CriticalSection() { DeleteCriticalSection(&m_section); }
    void Enter() { EnterCriticalSection(&m_section); }
    void Leave() { LeaveCriticalSection(&m_section); }

private:
    CRITICAL_SECTION m_section;
};

// Holds a lockable object such as a CriticalSection until the end of the block.
template <class T>
class Lock {
public:
    Lock(T* object) : m_object(object)
    {
        m_object->Enter();
        m_entered = TRUE;
    }
    // Original: CHAIN.DLL 0x206d1950
    ~Lock() { m_object->Leave(); }

private:
    T* m_object;
    BOOL m_entered; // Set, but never read.
};

class Semaphore {
public:
    Semaphore(LONG initialCount, LONG maximumCount) { m_handle = CreateSemaphore(NULL, initialCount, maximumCount, NULL); }
    // Original: CHAIN.DLL 0x206d1560
    // FUNCTION: CHAIN 0x206d1560
    ~Semaphore() { CloseHandle(m_handle); }
    BOOL Wait() { return WaitForSingleObject(m_handle, INFINITE) == WAIT_OBJECT_0; }
    void Release() { ReleaseSemaphore(m_handle, 1, NULL); }

private:
    HANDLE m_handle;
};

class Thread {
public:
    Thread() : m_handle(NULL), m_id(0) {}
    // Original: CHAIN.DLL 0x206d1570
    // FUNCTION: CHAIN 0x206d1570
    ~Thread() { Close(); }
    void Start(LPTHREAD_START_ROUTINE routine, void* parameter, DWORD stackSize)
    {
        m_handle = CreateThread(NULL, stackSize, routine, parameter, 0, &m_id);
    }
    void Wait()
    {
        if (m_handle)
            WaitForSingleObject(m_handle, INFINITE);
    }
    void Close()
    {
        if (m_handle) {
            CloseHandle(m_handle);
            m_handle = NULL;
        }
    }

private:
    HANDLE m_handle;
    DWORD m_id;
};

#endif
