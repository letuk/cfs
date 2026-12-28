#ifndef COMBATFS_DIRECT3D_COMPAT_H
#define COMBATFS_DIRECT3D_COMPAT_H

#include "directdraw_compat.h"
#include <d3dtypes.h>

#ifdef __cplusplus
extern "C" {
#endif

// Public Direct3D 3 declarations from the installed Windows SDK, retained
// for the VC5 toolchain. The retail descriptor copy is 252 bytes (DX6).
typedef struct _D3DTRANSFORMCAPS {
    DWORD dwSize;
    DWORD dwCaps;
} D3DTRANSFORMCAPS, *LPD3DTRANSFORMCAPS;

typedef struct _D3DLIGHTINGCAPS {
    DWORD dwSize;
    DWORD dwCaps;
    DWORD dwLightingModel;
    DWORD dwNumLights;
} D3DLIGHTINGCAPS, *LPD3DLIGHTINGCAPS;

typedef struct _D3DPrimCaps {
    DWORD dwSize;
    DWORD dwMiscCaps;
    DWORD dwRasterCaps;
    DWORD dwZCmpCaps;
    DWORD dwSrcBlendCaps;
    DWORD dwDestBlendCaps;
    DWORD dwAlphaCmpCaps;
    DWORD dwShadeCaps;
    DWORD dwTextureCaps;
    DWORD dwTextureFilterCaps;
    DWORD dwTextureBlendCaps;
    DWORD dwTextureAddressCaps;
    DWORD dwStippleWidth;
    DWORD dwStippleHeight;
} D3DPRIMCAPS, *LPD3DPRIMCAPS;

typedef struct _D3DDeviceDesc {
    DWORD            dwSize;
    DWORD            dwFlags;
    D3DCOLORMODEL    dcmColorModel;
    DWORD            dwDevCaps;
    D3DTRANSFORMCAPS dtcTransformCaps;
    BOOL             bClipping;
    D3DLIGHTINGCAPS  dlcLightingCaps;
    D3DPRIMCAPS      dpcLineCaps;
    D3DPRIMCAPS      dpcTriCaps;
    DWORD            dwDeviceRenderBitDepth;
    DWORD            dwDeviceZBufferBitDepth;
    DWORD            dwMaxBufferSize;
    DWORD            dwMaxVertexCount;
    DWORD        dwMinTextureWidth, dwMinTextureHeight;
    DWORD        dwMaxTextureWidth, dwMaxTextureHeight;
    DWORD        dwMinStippleWidth, dwMaxStippleWidth;
    DWORD        dwMinStippleHeight, dwMaxStippleHeight;
    DWORD       dwMaxTextureRepeat;
    DWORD       dwMaxTextureAspectRatio;
    DWORD       dwMaxAnisotropy;
    D3DVALUE    dvGuardBandLeft;
    D3DVALUE    dvGuardBandTop;
    D3DVALUE    dvGuardBandRight;
    D3DVALUE    dvGuardBandBottom;
    D3DVALUE    dvExtentsAdjust;
    DWORD       dwStencilCaps;
    DWORD       dwFVFCaps;
    DWORD       dwTextureOpCaps;
    WORD        wMaxTextureBlendStages;
    WORD        wMaxSimultaneousTextures;
} D3DDEVICEDESC, *LPD3DDEVICEDESC;

#define D3DPTEXTURECAPS_PERSPECTIVE 0x00000001L
#define D3DPTFILTERCAPS_LINEAR 0x00000002L

typedef HRESULT (CALLBACK* LPD3DENUMDEVICESCALLBACK)(GUID*, LPSTR, LPSTR,
    LPD3DDEVICEDESC, LPD3DDEVICEDESC, void*);
typedef struct IDirect3DLight IDirect3DLight;
typedef IDirect3DLight* LPDIRECT3DLIGHT;
typedef struct IDirect3DMaterial3 IDirect3DMaterial3;
typedef IDirect3DMaterial3* LPDIRECT3DMATERIAL3;
typedef struct IDirect3DViewport3 IDirect3DViewport3;
typedef IDirect3DViewport3* LPDIRECT3DVIEWPORT3;
typedef struct IDirect3DDevice3 IDirect3DDevice3;
typedef IDirect3DDevice3* LPDIRECT3DDEVICE3;
typedef struct IDirect3DVertexBuffer IDirect3DVertexBuffer;
typedef IDirect3DVertexBuffer* LPDIRECT3DVERTEXBUFFER;
typedef struct _D3DFINDDEVICESEARCH _D3DFINDDEVICESEARCH;
typedef struct _D3DFINDDEVICESEARCH* LPD3DFINDDEVICESEARCH;
typedef struct _D3DFINDDEVICERESULT _D3DFINDDEVICERESULT;
typedef struct _D3DFINDDEVICERESULT* LPD3DFINDDEVICERESULT;
typedef struct _D3DVERTEXBUFFERDESC _D3DVERTEXBUFFERDESC;
typedef struct _D3DVERTEXBUFFERDESC* LPD3DVERTEXBUFFERDESC;
typedef HRESULT (CALLBACK* LPD3DENUMPIXELFORMATSCALLBACK)(LPDDPIXELFORMAT, void*);

extern const IID IID_IDirect3D3;
#undef INTERFACE
#define INTERFACE IDirect3D3
DECLARE_INTERFACE_(IDirect3D3, IUnknown)

{
    /*** IUnknown methods ***/
    STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID * ppvObj) PURE;
    STDMETHOD_(ULONG,AddRef)(THIS) PURE;
    STDMETHOD_(ULONG,Release)(THIS) PURE;

    /*** IDirect3D3 methods ***/
    STDMETHOD(EnumDevices)(THIS_ LPD3DENUMDEVICESCALLBACK,LPVOID) PURE;
    STDMETHOD(CreateLight)(THIS_ LPDIRECT3DLIGHT*,LPUNKNOWN) PURE;
    STDMETHOD(CreateMaterial)(THIS_ LPDIRECT3DMATERIAL3*,LPUNKNOWN) PURE;
    STDMETHOD(CreateViewport)(THIS_ LPDIRECT3DVIEWPORT3*,LPUNKNOWN) PURE;
    STDMETHOD(FindDevice)(THIS_ LPD3DFINDDEVICESEARCH,LPD3DFINDDEVICERESULT) PURE;
    STDMETHOD(CreateDevice)(THIS_ REFCLSID,LPDIRECTDRAWSURFACE4,LPDIRECT3DDEVICE3*,LPUNKNOWN) PURE;
    STDMETHOD(CreateVertexBuffer)(THIS_ LPD3DVERTEXBUFFERDESC,LPDIRECT3DVERTEXBUFFER*,DWORD,LPUNKNOWN) PURE;
    STDMETHOD(EnumZBufferFormats)(THIS_ REFCLSID,LPD3DENUMPIXELFORMATSCALLBACK,LPVOID) PURE;
    STDMETHOD(EvictManagedTextures)(THIS) PURE;
};

#ifdef __cplusplus
}
#endif

#endif
