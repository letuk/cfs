#ifndef COMBATFS_GRAPHICS_CAPABILITIES_H
#define COMBATFS_GRAPHICS_CAPABILITIES_H

#include "graphics_release.h"
#include "hardware_settings.h"

#ifdef __cplusplus
extern "C" {
#endif

// Reconstructed enumeration context. The callback compares the GUID and
// copies one complete DX6 descriptor through this verified two-pointer ABI.
typedef struct DeviceDescriptionRequest DeviceDescriptionRequest;
struct DeviceDescriptionRequest
{
    const GUID* guid;
    D3DDEVICEDESC* description;
};

HRESULT CALLBACK Find3DDeviceDescription(GUID* guid, LPSTR description, LPSTR name,
    D3DDEVICEDESC* hardware, D3DDEVICEDESC* software, void* context);
void Get3DDeviceDescription(IDirect3D3* direct3D, const GUID* guid, D3DDEVICEDESC* description);
BOOL SupportsSelectedTextureFiltering();
BOOL HasEnoughTextureMemory();
void GetGraphicsDisplayMode(int* width, int* height, int* bits);
BOOL CanUseHardwareBlit();

#ifdef __cplusplus
}
#endif

#endif
