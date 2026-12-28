#ifndef COMBATFS_DIRECTPLAY_H
#define COMBATFS_DIRECTPLAY_H

#include <windows.h>
#include <unknwn.h>

// Reconstructed class and member names. The retail object is 0x24 bytes, has
// no vptr, and owns its LoadLibrary reference. Returned COM interfaces expose
// IUnknown's verified QueryInterface/AddRef/Release slots (0, 1, 2).
// Only this common interface is needed by these wrappers; the requested IIDs
// are retained verbatim without guessing additional interface members.
typedef BOOL (CALLBACK *PlayProviderCallback)(GUID*, LPSTR, DWORD, DWORD, LPVOID);

class DirectPlayLibrary
{
public:
    DirectPlayLibrary();
    ~DirectPlayLibrary();

    BOOL IsAvailable() const;
    HRESULT CreateInterface(GUID* provider, IUnknown** result);
    int CreateLobby(IUnknown** result);
    int EnumerateProviders(PlayProviderCallback callback, void* context);

private:
    DirectPlayLibrary(const DirectPlayLibrary&);
    DirectPlayLibrary& operator=(const DirectPlayLibrary&);

    typedef HRESULT (WINAPI *CreateProc)(GUID*, IUnknown**, IUnknown*);
    typedef HRESULT (WINAPI *CreateLobbyProc)(GUID*, IUnknown**, IUnknown*, void*, DWORD);
    typedef HRESULT (WINAPI *EnumerateProc)(PlayProviderCallback, void*);

    HMODULE m_module;              // +0x00
    BOOL m_available;              // +0x04
    GUID m_defaultProvider;        // +0x08
    CreateProc m_create;           // +0x18
    CreateLobbyProc m_createLobby; // +0x1c
    EnumerateProc m_enumerate;     // +0x20
};

extern DirectPlayLibrary g_directPlay;

int CreatePlayInterface(GUID* provider, IUnknown** result);
int CreatePlayLobby(IUnknown** result);
int EnumeratePlayProviders(PlayProviderCallback callback, void* context);
BOOL IsDirectPlayAvailable();
int TestPlayLobbyStartup(void** lobby, ULONG* flags, int reserved);
int ConnectPlayLobby(void* lobby, void** result);

#endif
