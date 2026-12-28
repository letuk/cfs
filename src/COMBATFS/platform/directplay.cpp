#include "directplay.h"

// The default provider uses the null identifier supplied by uuid.lib.
// GLOBAL: COMBATFS 0x0041a8b0
extern "C" const GUID GUID_NULL;

// DirectX 6 SDK dxguid.lib provides the ANSI DirectPlay interfaces.
// GLOBAL: COMBATFS 0x00419d10
extern "C" const IID IID_IDirectPlay4A;
// GLOBAL: COMBATFS 0x00419dd0
extern "C" const IID IID_IDirectPlayLobby3A;

// Original: COMBATFS.EXE 0x00414a70
// FUNCTION: COMBATFS 0x00414a70
DirectPlayLibrary::DirectPlayLibrary()
{
    m_available = FALSE;
    m_module = NULL;
    m_defaultProvider = GUID_NULL;
    m_module = LoadLibraryA("dplayx");
    if (m_module) {
        m_enumerate = (EnumerateProc)GetProcAddress(m_module, "DirectPlayEnumerateA");
        m_create = (CreateProc)GetProcAddress(m_module, "DirectPlayCreate");
        m_createLobby = (CreateLobbyProc)GetProcAddress(m_module, "DirectPlayLobbyCreateA");
        IUnknown* play;
        if (CreateInterface(&m_defaultProvider, &play) == S_OK) {
            m_available = TRUE;
            play->Release();
        }
    }
}

// Original: COMBATFS.EXE 0x00414b10
// FUNCTION: COMBATFS 0x00414b10
DirectPlayLibrary::~DirectPlayLibrary()
{
    m_enumerate = NULL;
    m_create = NULL;
    m_createLobby = NULL;
    m_available = FALSE;
    FreeLibrary(m_module);
    m_module = NULL;
}

// Original: COMBATFS.EXE 0x00414b30
// FUNCTION: COMBATFS 0x00414b30
BOOL DirectPlayLibrary::IsAvailable() const
{
    return m_available;
}

// Original: COMBATFS.EXE 0x00414b40
// FUNCTION: COMBATFS 0x00414b40
HRESULT DirectPlayLibrary::CreateInterface(GUID* provider, IUnknown** result)
{
    IUnknown* base = NULL;
    IUnknown* play = NULL;
    *result = NULL;
    HRESULT status = m_create(provider, &base, NULL);
    if (status != S_OK)
        return status;

    status = base->QueryInterface(IID_IDirectPlay4A, (void**)&play);
    if (status == S_OK)
        *result = play;
    if (base)
        base->Release();
    return status;
}

// Original: COMBATFS.EXE 0x00414bb0
// FUNCTION: COMBATFS 0x00414bb0
int DirectPlayLibrary::CreateLobby(IUnknown** result)
{
    IUnknown* base = NULL;
    IUnknown* lobby = NULL;
    *result = NULL;
    if (m_createLobby(NULL, &base, NULL, NULL, 0) != S_OK)
        return -1;

    if (base->QueryInterface(IID_IDirectPlayLobby3A, (void**)&lobby) == S_OK)
        *result = lobby;
    if (base)
        base->Release();
    // Retail reports success even when QueryInterface failed.
    return 0;
}

// Original: COMBATFS.EXE 0x00414c20
// FUNCTION: COMBATFS 0x00414c20
int DirectPlayLibrary::EnumerateProviders(PlayProviderCallback callback, void* context)
{
    return m_enumerate(callback, context) == S_OK ? 0 : -1;
}

// This build does not support being launched from a DirectPlay lobby.
// Original: COMBATFS.EXE 0x00415e70
// FUNCTION: COMBATFS 0x00415e70
int TestPlayLobbyStartup(void** lobby, ULONG* flags, int reserved)
{
    return -1;
}

// Original: COMBATFS.EXE 0x00415e80
// FUNCTION: COMBATFS 0x00415e80
int CreatePlayInterface(GUID* provider, IUnknown** result)
{
    int status = 0;
    if (g_directPlay.CreateInterface(provider, result) != S_OK)
        status = -1;
    return status;
}

// Original: COMBATFS.EXE 0x00415eb0
// FUNCTION: COMBATFS 0x00415eb0
int CreatePlayLobby(IUnknown** result)
{
    int status = 0;
    if (g_directPlay.CreateLobby(result) != 0)
        status = -1;
    return status;
}

// Original: COMBATFS.EXE 0x00415ed0
// FUNCTION: COMBATFS 0x00415ed0
int EnumeratePlayProviders(PlayProviderCallback callback, void* context)
{
    int status = 0;
    if (g_directPlay.EnumerateProviders(callback, context) != 0)
        status = -1;
    return status;
}

// Original: COMBATFS.EXE 0x00415f00
// FUNCTION: COMBATFS 0x00415f00
BOOL IsDirectPlayAvailable()
{
    return g_directPlay.IsAvailable();
}

// The retail linker folded this stub with the identical memory_size_get and
// memory_size_set providers; the FS6API table references all three here.
// Original: COMBATFS.EXE 0x00415f10
// The PDB maps the shared body to GetMemorySize.
int ConnectPlayLobby(void* lobby, void** result)
{
    return -1;
}
