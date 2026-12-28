#ifndef COMBATFS_DIRECTDRAW_COMPAT_H
#define COMBATFS_DIRECTDRAW_COMPAT_H

#include <ddraw.h>

#ifdef __cplusplus
extern "C" {
#endif

// Also absent from VC5; SDK 10.0.26100.0 verifies the retail lock flag.
#ifndef DDLOCK_NOSYSLOCK
#define DDLOCK_NOSYSLOCK 0x00000800L
#endif
#ifndef DDSCAPS_LOCALVIDMEM
#define DDSCAPS_LOCALVIDMEM 0x10000000L
#endif

// Public DirectDraw 4 declarations absent from the bundled VC5 SDK. Verified
// against the installed Windows SDK 10.0.26100.0 ddraw.h and retail IID/calls.
// This declares the complete interface; native DDRAW.dll supplies its code.
#ifndef HMONITOR_DECLARED
#define HMONITOR_DECLARED
DECLARE_HANDLE(HMONITOR);
#endif
typedef struct _DDSURFACEDESC2 _DDSURFACEDESC2;
typedef struct _DDSURFACEDESC2* LPDDSURFACEDESC2;
typedef struct _DDSCAPS2
{
    DWORD       dwCaps;         // capabilities of surface wanted
    DWORD       dwCaps2;
    DWORD       dwCaps3;
    union
    {
        DWORD       dwCaps4;
        DWORD       dwVolumeDepth;
    };
} DDSCAPS2;
typedef struct _DDSCAPS2* LPDDSCAPS2;
typedef struct IDirectDrawSurface4 IDirectDrawSurface4;
typedef IDirectDrawSurface4* LPDIRECTDRAWSURFACE4;
typedef HRESULT (CALLBACK* LPDDENUMMODESCALLBACK2)(LPDDSURFACEDESC2, LPVOID);
typedef HRESULT (CALLBACK* LPDDENUMSURFACESCALLBACK2)(LPDIRECTDRAWSURFACE4, LPDDSURFACEDESC2, LPVOID);
typedef BOOL (CALLBACK* LPDDENUMCALLBACKEXA)(GUID*, LPSTR, LPSTR, LPVOID, HMONITOR);

#define MAX_DDDEVICEID_STRING 512
typedef struct tagDDDEVICEIDENTIFIER
{
    char    szDriver[MAX_DDDEVICEID_STRING];
    char    szDescription[MAX_DDDEVICEID_STRING];
    LARGE_INTEGER liDriverVersion;
    DWORD   dwVendorId;
    DWORD   dwDeviceId;
    DWORD   dwSubSysId;
    DWORD   dwRevision;
    GUID    guidDeviceIdentifier;
} DDDEVICEIDENTIFIER, *LPDDDEVICEIDENTIFIER;

typedef struct _DDCAPS_DX6
{
 DWORD   dwSize;                 // size of the DDDRIVERCAPS structure
 DWORD   dwCaps;                 // driver specific capabilities
 DWORD   dwCaps2;                // more driver specific capabilites
 DWORD   dwCKeyCaps;             // color key capabilities of the surface
 DWORD   dwFXCaps;               // driver specific stretching and effects capabilites
 DWORD   dwFXAlphaCaps;          // alpha caps
 DWORD   dwPalCaps;              // palette capabilities
 DWORD   dwSVCaps;               // stereo vision capabilities
 DWORD   dwAlphaBltConstBitDepths;       // DDBD_2,4,8
 DWORD   dwAlphaBltPixelBitDepths;       // DDBD_1,2,4,8
 DWORD   dwAlphaBltSurfaceBitDepths;     // DDBD_1,2,4,8
 DWORD   dwAlphaOverlayConstBitDepths;   // DDBD_2,4,8
 DWORD   dwAlphaOverlayPixelBitDepths;   // DDBD_1,2,4,8
 DWORD   dwAlphaOverlaySurfaceBitDepths; // DDBD_1,2,4,8
 DWORD   dwZBufferBitDepths;             // DDBD_8,16,24,32
 DWORD   dwVidMemTotal;          // total amount of video memory
 DWORD   dwVidMemFree;           // amount of free video memory
 DWORD   dwMaxVisibleOverlays;   // maximum number of visible overlays
 DWORD   dwCurrVisibleOverlays;  // current number of visible overlays
 DWORD   dwNumFourCCCodes;       // number of four cc codes
 DWORD   dwAlignBoundarySrc;     // source rectangle alignment
 DWORD   dwAlignSizeSrc;         // source rectangle byte size
 DWORD   dwAlignBoundaryDest;    // dest rectangle alignment
 DWORD   dwAlignSizeDest;        // dest rectangle byte size
 DWORD   dwAlignStrideAlign;     // stride alignment
 DWORD   dwRops[DD_ROP_SPACE];   // ROPS supported
 DDSCAPS ddsOldCaps;             // Was DDSCAPS  ddsCaps. ddsCaps is of type DDSCAPS2 for DX6
 DWORD   dwMinOverlayStretch;    // minimum overlay stretch factor multiplied by 1000, eg 1000 == 1.0, 1300 == 1.3
 DWORD   dwMaxOverlayStretch;    // maximum overlay stretch factor multiplied by 1000, eg 1000 == 1.0, 1300 == 1.3
 DWORD   dwMinLiveVideoStretch;  // minimum live video stretch factor multiplied by 1000, eg 1000 == 1.0, 1300 == 1.3
 DWORD   dwMaxLiveVideoStretch;  // maximum live video stretch factor multiplied by 1000, eg 1000 == 1.0, 1300 == 1.3
 DWORD   dwMinHwCodecStretch;    // minimum hardware codec stretch factor multiplied by 1000, eg 1000 == 1.0, 1300 == 1.3
 DWORD   dwMaxHwCodecStretch;    // maximum hardware codec stretch factor multiplied by 1000, eg 1000 == 1.0, 1300 == 1.3
 DWORD   dwReserved1;            // reserved
 DWORD   dwReserved2;            // reserved
 DWORD   dwReserved3;            // reserved
 DWORD   dwSVBCaps;              // driver specific capabilities for System->Vmem blts
 DWORD   dwSVBCKeyCaps;          // driver color key capabilities for System->Vmem blts
 DWORD   dwSVBFXCaps;            // driver FX capabilities for System->Vmem blts
 DWORD   dwSVBRops[DD_ROP_SPACE];// ROPS supported for System->Vmem blts
 DWORD   dwVSBCaps;              // driver specific capabilities for Vmem->System blts
 DWORD   dwVSBCKeyCaps;          // driver color key capabilities for Vmem->System blts
 DWORD   dwVSBFXCaps;            // driver FX capabilities for Vmem->System blts
 DWORD   dwVSBRops[DD_ROP_SPACE];// ROPS supported for Vmem->System blts
 DWORD   dwSSBCaps;              // driver specific capabilities for System->System blts
 DWORD   dwSSBCKeyCaps;          // driver color key capabilities for System->System blts
 DWORD   dwSSBFXCaps;            // driver FX capabilities for System->System blts
 DWORD   dwSSBRops[DD_ROP_SPACE];// ROPS supported for System->System blts
 DWORD   dwMaxVideoPorts;        // maximum number of usable video ports
 DWORD   dwCurrVideoPorts;       // current number of video ports used
 DWORD   dwSVBCaps2;             // more driver specific capabilities for System->Vmem blts
 DWORD   dwNLVBCaps;               // driver specific capabilities for non-local->local vidmem blts
 DWORD   dwNLVBCaps2;              // more driver specific capabilities non-local->local vidmem blts
 DWORD   dwNLVBCKeyCaps;           // driver color key capabilities for non-local->local vidmem blts
 DWORD   dwNLVBFXCaps;             // driver FX capabilities for non-local->local blts
 DWORD   dwNLVBRops[DD_ROP_SPACE]; // ROPS supported for non-local->local blts
// Members added for DX6 release
 DDSCAPS2 ddsCaps;               // Surface Caps
} DDCAPS_DX6;

extern const IID IID_IDirectDraw4;
#undef INTERFACE
#define INTERFACE IDirectDraw4
DECLARE_INTERFACE_( IDirectDraw4, IUnknown )

{
    /*** IUnknown methods ***/
    STDMETHOD(QueryInterface) (THIS_ REFIID riid, LPVOID FAR * ppvObj) PURE;
    STDMETHOD_(ULONG,AddRef) (THIS)  PURE;
    STDMETHOD_(ULONG,Release) (THIS) PURE;
    /*** IDirectDraw methods ***/
    STDMETHOD(Compact)(THIS) PURE;
    STDMETHOD(CreateClipper)(THIS_ DWORD, LPDIRECTDRAWCLIPPER FAR*, IUnknown FAR * ) PURE;
    STDMETHOD(CreatePalette)(THIS_ DWORD, LPPALETTEENTRY, LPDIRECTDRAWPALETTE FAR*, IUnknown FAR * ) PURE;
    STDMETHOD(CreateSurface)(THIS_  LPDDSURFACEDESC2, LPDIRECTDRAWSURFACE4 FAR *, IUnknown FAR *) PURE;
    STDMETHOD(DuplicateSurface)( THIS_ LPDIRECTDRAWSURFACE4, LPDIRECTDRAWSURFACE4 FAR * ) PURE;
    STDMETHOD(EnumDisplayModes)( THIS_ DWORD, LPDDSURFACEDESC2, LPVOID, LPDDENUMMODESCALLBACK2 ) PURE;
    STDMETHOD(EnumSurfaces)(THIS_ DWORD, LPDDSURFACEDESC2, LPVOID,LPDDENUMSURFACESCALLBACK2 ) PURE;
    STDMETHOD(FlipToGDISurface)(THIS) PURE;
    STDMETHOD(GetCaps)( THIS_ LPDDCAPS, LPDDCAPS) PURE;
    STDMETHOD(GetDisplayMode)( THIS_ LPDDSURFACEDESC2) PURE;
    STDMETHOD(GetFourCCCodes)(THIS_  LPDWORD, LPDWORD ) PURE;
    STDMETHOD(GetGDISurface)(THIS_ LPDIRECTDRAWSURFACE4 FAR *) PURE;
    STDMETHOD(GetMonitorFrequency)(THIS_ LPDWORD) PURE;
    STDMETHOD(GetScanLine)(THIS_ LPDWORD) PURE;
    STDMETHOD(GetVerticalBlankStatus)(THIS_ LPBOOL ) PURE;
    STDMETHOD(Initialize)(THIS_ GUID FAR *) PURE;
    STDMETHOD(RestoreDisplayMode)(THIS) PURE;
    STDMETHOD(SetCooperativeLevel)(THIS_ HWND, DWORD) PURE;
    STDMETHOD(SetDisplayMode)(THIS_ DWORD, DWORD,DWORD, DWORD, DWORD) PURE;
    STDMETHOD(WaitForVerticalBlank)(THIS_ DWORD, HANDLE ) PURE;
    /*** Added in the v2 interface ***/
    STDMETHOD(GetAvailableVidMem)(THIS_ LPDDSCAPS2, LPDWORD, LPDWORD) PURE;
    /*** Added in the V4 Interface ***/
    STDMETHOD(GetSurfaceFromDC) (THIS_ HDC, LPDIRECTDRAWSURFACE4 *) PURE;
    STDMETHOD(RestoreAllSurfaces)(THIS) PURE;
    STDMETHOD(TestCooperativeLevel)(THIS) PURE;
    STDMETHOD(GetDeviceIdentifier)(THIS_ LPDDDEVICEIDENTIFIER, DWORD ) PURE;
};

#ifdef __cplusplus
}
#endif

#endif
