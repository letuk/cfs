#ifndef COMBATFS_OVERLAY_DAMAGE_H
#define COMBATFS_OVERLAY_DAMAGE_H

#include "graphics_release.h"

// Reconstruction-only helper for RECT and PIXRECT with exclusive bounds.
// Retail saves the destination before SetRectRgn and reloads the source
// region afterwards at all three call sites.
template<class Bounds>
inline void AddOverlayDamage(const Bounds& area)
{
    HRGN destination = g_overlayDirtyRegion;
    if (g_overlayDirtyRegion) {
        SetRectRgn(g_overlayWorkRegion,
            area.left > 0 ? area.left : 0,
            area.top > 0 ? area.top : 0,
            area.right < g_displayWidth ? area.right : g_displayWidth,
            area.bottom < g_displayHeight ? area.bottom : g_displayHeight);
        CombineRgn(destination, g_overlayDirtyRegion, g_overlayWorkRegion, RGN_OR);
    }
}

#endif
