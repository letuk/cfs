#include "cursor_bitmap.h"
#include "graphics_release.h"
#include "graphics_surfaces.h"
#include "overlay_damage.h"

// Original: COMBATFS.EXE 0x004165f0
// FUNCTION: COMBATFS 0x004165f0
void UpdateCursorBitmapPosition(CursorBitmap* bitmap)
{
    POINT position;
    RECT rectangle;
    RECT damage;
    HCURSOR cursor = GetCursor();
    if (!bitmap || !g_backSurface) return;
    BOOL changed = FALSE;
    if (bitmap->cursor != cursor) {
        SetCursorBitmapCursor(bitmap, cursor);
        changed = TRUE;
    }
    if (bitmap->cursor) {
        GetCursorPos(&position);
        position.x -= bitmap->hotspot.x;
        position.y -= bitmap->hotspot.y;
        rectangle.left = position.x;
        rectangle.top = position.y;
        rectangle.right = position.x + bitmap->image.dim.x;
        rectangle.bottom = position.y + bitmap->image.dim.y;
    } else {
        rectangle.left = 0;
        rectangle.top = 0;
        rectangle.right = 0;
        rectangle.bottom = 0;
    }
    // Retail compares against previousRect, which trails currentRect by a frame.
    if (changed || rectangle.left != bitmap->previousRect.left ||
        rectangle.top != bitmap->previousRect.top) {
        UnionRect(&damage, &rectangle, &bitmap->previousRect);
        AddOverlayDamage(damage);
        FillClippedGraphicsRectangle(g_backSurface, damage.left, damage.top,
            damage.right - damage.left, damage.bottom - damage.top, 0);
    }
    bitmap->previousRect = bitmap->currentRect;
    bitmap->currentRect = rectangle;
}
