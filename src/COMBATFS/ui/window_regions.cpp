#include "window_regions.h"
#include <fs6/window_bounds.h>
#include "app_window_internal.h"
#include "graphics/graphics_overlay.h"
#include "memory/memory.h"

// Original: COMBATFS.EXE 0x00407190
// FUNCTION: COMBATFS 0x00407190
void UpdateAppWindowRegion(AWIND* window)
{
    ++g_windowOverlayGeneration;
    AppWindowData* data = (AppWindowData*)window->api_data;
    SetWindowRgn(data->child, NULL, TRUE);
    data->region = NULL;
    RECT rectangle;
    if (window->window_flags & 0x100) {
        rectangle.bottom = rectangle.top = rectangle.right = rectangle.left = 0;
        data->region = CreateRectRgnIndirect(&rectangle);
        if (data->region)
            SetWindowRgn(data->child, data->region, TRUE);
    } else if (window->window_bounds && !(window->window_flags & 0x40000800) &&
        window->min.x == window->max.x && window->max.x &&
        window->min.y == window->max.y && window->max.y) {
        if (CompareMemoryBlocks(window->window_bounds, "FS6BOUND", 8) == 0) {
            BOUNDS* bounds = window->window_bounds;
            ULONG* command = bounds->new_format.data;
            for (int item = 0; item < (int)bounds->new_format.item_count; ++item, ++command) {
                HRGN part = NULL;
                switch (*command) {
                case 1:
                    MoveMemoryBlock(&rectangle, command + 1, sizeof(rectangle));
                    rectangle.left = rectangle.left * data->imageToClientX >> 16;
                    rectangle.right = rectangle.right * data->imageToClientX >> 16;
                    rectangle.top = rectangle.top * data->imageToClientY >> 16;
                    rectangle.bottom = rectangle.bottom * data->imageToClientY >> 16;
                    part = CreateRectRgnIndirect(&rectangle);
                    command += 4;
                    break;
                case 2:
                    {
                        // command[1] holds the point count; retail rereads it at
                        // every use. The stream is x,y pairs, and retail uses
                        // logical shifts for polygons, unlike its arithmetic
                        // rectangle/scanline shifts.
                        LONG* points;
                        AllocateMemory(1, command[1] * sizeof(POINT), (void**)&points, FALSE);
                        MoveMemoryBlock(points, command + 2, command[1] * sizeof(POINT));
                        for (int coordinate = 0; coordinate < (int)command[1] * 2; coordinate += 2) {
                            points[coordinate] = (ULONG)(points[coordinate] * data->imageToClientX) >> 16;
                            points[coordinate + 1] = (ULONG)(points[coordinate + 1] * data->imageToClientY) >> 16;
                        }
                        part = CreatePolygonRgn((POINT*)points, command[1], WINDING);
                        FreeMemory((void**)&points);
                        command += command[1] * 2 + 1;
                    }
                    break;
                }
                if (data->region || part) {
                    if (!data->region) {
                        data->region = part;
                    } else {
                        CombineRgn(data->region, data->region, part, RGN_OR);
                        DeleteObject(part);
                    }
                }
            }
        } else {
            OLD_BOUNDS* scanlines = &window->window_bounds->old_format;
            for (int y = 0; y < window->max.y; ++y) {
                if (scanlines[y].right > window->max.x) break;
                rectangle.left = scanlines[y].left * data->imageToClientX >> 16;
                rectangle.right = (scanlines[y].right + 1) * data->imageToClientX >> 16;
                rectangle.top = y * data->imageToClientY >> 16;
                rectangle.bottom = (y + 1) * data->imageToClientY >> 16;
                HRGN part = CreateRectRgnIndirect(&rectangle);
                if (data->region || part) {
                    if (!data->region) {
                        data->region = part;
                    } else {
                        CombineRgn(data->region, data->region, part, RGN_OR);
                        DeleteObject(part);
                    }
                }
            }
        }
        if (data->region && GetRgnBox(data->region, &rectangle) == SIMPLEREGION &&
            !rectangle.left && !rectangle.top && rectangle.right == window->blit_size.x &&
            rectangle.bottom == window->blit_size.y) {
            DeleteObject(data->region);
            data->region = NULL;
        }
        if (data->region)
            SetWindowRgn(data->child, data->region, TRUE);
    }
}
