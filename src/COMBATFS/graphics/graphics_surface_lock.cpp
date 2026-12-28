#include "graphics_surfaces.h"
#include "directdraw_compat.h"

// Original: COMBATFS.EXE 0x00415b30
// FUNCTION: COMBATFS 0x00415b30
BOOL LockGraphicsSurface(IDirectDrawSurface* surface, IMAGE* image)
{
    DDSURFACEDESC description;
    description.dwSize = sizeof(description);
    HRESULT result = surface->Lock(NULL, &description, DDLOCK_WAIT | DDLOCK_NOSYSLOCK, NULL);
    if (result == DDERR_SURFACELOST) {
        result = surface->Restore();
        if (result == DD_OK)
            result = surface->Lock(NULL, &description, DDLOCK_WAIT | DDLOCK_NOSYSLOCK, NULL);
        else
            return FALSE;
    }
    if (result == DD_OK) {
        if (image) {
            image->image = (char*)description.lpSurface;
            image->pitch = description.lPitch;
            image->dim.x = description.dwWidth;
            image->dim.y = description.dwHeight;
            image->surface = surface;
            image->rowtbl = NULL;
            // The retail IMAGE length field is not written by this borrowed view.
            switch (description.ddpfPixelFormat.dwRGBBitCount) {
            case 24:
                image->format = IMG_24_BIT;
                return TRUE;
            case 32:
                image->format = IMG_32_BIT;
                return TRUE;
            case 16:
                image->format = description.ddpfPixelFormat.dwRBitMask == 0x7c00 ?
                    IMG_15_BIT : IMG_16_BIT;
                return TRUE;
            case 8:
                image->format = IMG_8_BIT_INDEXED;
                break;
            default:
                image->format = IMG_8_BIT_INDEXED;
                break;
            }
        }
        return TRUE;
    }
    return FALSE;
}

// Original: COMBATFS.EXE 0x00415c70
// FUNCTION: COMBATFS 0x00415c70
BOOL UnlockGraphicsSurface(IDirectDrawSurface* surface)
{
    HRESULT result = surface->Unlock(NULL);
    return result == DD_OK;
}
