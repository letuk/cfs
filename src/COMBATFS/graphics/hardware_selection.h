#ifndef COMBATFS_HARDWARE_SELECTION_H
#define COMBATFS_HARDWARE_SELECTION_H

#include "hardware_settings.h"
#include "direct3d_compat.h"

#ifdef __cplusplus
extern "C" {
#endif

extern const IID IID_IDirect3DHALDevice;
extern D3DDEVICEDESC g_hardware3DDescription;

HRESULT CALLBACK SelectHardware3DDevice(GUID* guid, LPSTR description, LPSTR name,
    D3DDEVICEDESC* hardware, D3DDEVICEDESC* software, void* context);
BOOL CALLBACK SelectHardwareDrawAdapter(GUID* guid, LPSTR description, LPSTR name, void* context);
void SelectDefaultDrawAdapter(HARDWARE_SETTINGS* settings);
void SelectDefault3DDevice(HARDWARE_SETTINGS* settings);

#ifdef __cplusplus
}
#endif

#endif
