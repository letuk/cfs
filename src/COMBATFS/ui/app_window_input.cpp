#include "app_window_services_internal.h"
#include "application/application_help.h"
#include "application/application_loop.h"
#include "application/application_state.h"
#include "application/application_timer.h"
#include "application/events.h"
#include "floating_window.h"
#include "graphics/graphics_initialization.h"
#include "memory/memory.h"
#include "input/mouse_sense_internal.h"
#include "input/mouse_yoke.h"
#include "window_mode.h"
#include <commctrl.h>
#include <string.h>

// FS6 mouse rectangle event flags (MOUSERECT::mouse_flags). The values match
// the flags the handlers receive; MOUSE_KEY marks the keyboard message the 3D
// dialog window forwards.
enum
{
    MOUSE_RIGHTSINGLE = 0x80000000,
    MOUSE_MIDDLESINGLE = 0x40000000,
    MOUSE_LEFTSINGLE = 0x20000000,
    MOUSE_RIGHTDOUBLE = 0x10000000,
    MOUSE_MIDDLEDOUBLE = 0x08000000,
    MOUSE_LEFTDOUBLE = 0x04000000,
    MOUSE_RIGHTDRAG = 0x02000000,
    MOUSE_MIDDLEDRAG = 0x01000000,
    MOUSE_LEFTDRAG = 0x00800000,
    MOUSE_MOVE = 0x00400000,
    MOUSE_DOWN_REPEAT = 0x00200000,
    MOUSE_KEY = 0x00100000,
    MOUSE_RIGHTRELEASE = 0x00080000,
    MOUSE_MIDDLERELEASE = 0x00040000,
    MOUSE_LEFTRELEASE = 0x00020000
};

// Private window messages routed through the mouse rectangles.
enum
{
    WM_APP_WINDOW_KEY = WM_USER + 104,
    WM_APP_WINDOW_HELP = WM_USER + 106
};

// Routes a mouse or private input message of an app window: mouse rectangles
// handle it first, then the window frame hit test, activation and context
// menus.
// Original: COMBATFS.EXE 0x00407670
// FUNCTION: COMBATFS 0x00407670
LRESULT RouteAppWindowInput(HWND window, UINT message, WPARAM wParam, LPARAM lParam,
    POINT* point, AWIND* applicationWindow, AppWindowData* data)
{
    RECT frame;
    MSG relay;
    AppWindowInput input;

    if (g_mouseYokeActive)
        return SendMessageA(g_mainWindow, message, wParam, lParam);
    if (g_capturedMouseRectangle && message == WM_MOUSEMOVE &&
        !(wParam & (MK_LBUTTON | MK_RBUTTON | MK_MBUTTON))) {
        g_capturedMouseRectangle = NULL;
        FillMemoryBlock(&g_repeatedInputMessage, 0, sizeof(g_repeatedInputMessage));
        g_inputRepeatDelay = 0;
        g_inputRepeatInterval = 0;
    }
    if (g_graphicsWindowState) {
        if (data->tooltip && g_mouseSenseHelpEnabled) {
            relay.hwnd = window;
            relay.message = message;
            relay.wParam = wParam;
            relay.lParam = lParam;
            relay.time = GetMessageTime();
            DWORD position = GetMessagePos();
            relay.pt.x = MAKEPOINTS(position).x;
            relay.pt.y = MAKEPOINTS(position).y;
            SendMessageA(data->tooltip, TTM_RELAYEVENT, 0, (LPARAM)&relay);
        }
        input.window = window;
        input.message = message;
        input.lParam = lParam;
        input.wParam = wParam;
        input.applicationWindow = applicationWindow;
        input.data = data;
        input.point.x = point->x;
        input.point.y = point->y;
        if (applicationWindow->window_flags & 0x90400) {
            input.point.x = data->clientToImageX * point->x >> 16;
            input.point.y = data->clientToImageY * point->y >> 16;
        }
        if (VisitRecords(&data->mouseRectangles, &input, DispatchMouseSenseInput))
            return message == WM_NCHITTEST;
    }
    if (g_capturedMouseRectangle && g_repeatedInputMessage.window) {
        g_capturedMouseRectangle = NULL;
        FillMemoryBlock(&g_repeatedInputMessage, 0, sizeof(g_repeatedInputMessage));
        g_inputRepeatDelay = 0;
        g_inputRepeatInterval = 0;
    }
    switch (message) {
    case WM_NCHITTEST:
        if (!(applicationWindow->window_flags & 0x40000000)) {
            LRESULT hit = DefWindowProcA(window, message, wParam, lParam);
            if (hit != HTCLIENT)
                return hit;
            if (applicationWindow->min.x != applicationWindow->max.x ||
                applicationWindow->min.y != applicationWindow->max.y ||
                (!applicationWindow->min.x && !applicationWindow->min.y) ||
                (applicationWindow->window_flags & 0x80400)) {
                // Sizable window: a 10 pixel border around the image resizes
                // it, except along an axis whose minimum and maximum agree.
                if (applicationWindow->window_flags & 0x60000000)
                    return HTCLIENT;
                GetWindowRect(window, &frame);
                frame.left += 10;
                frame.top += 10;
                frame.right -= 10;
                frame.bottom -= 10;
                int x = MAKEPOINTS(lParam).x;
                if (x < frame.left && MAKEPOINTS(lParam).y < frame.top) {
                    if (!(applicationWindow->window_flags & 0x80400) &&
                        applicationWindow->min.x == applicationWindow->max.x &&
                        applicationWindow->min.x)
                        return HTTOP;
                    if (!(applicationWindow->window_flags & 0x80400) &&
                        applicationWindow->min.y == applicationWindow->max.y &&
                        applicationWindow->min.y)
                        return HTLEFT;
                    return HTTOPLEFT;
                }
                if (x < frame.left && MAKEPOINTS(lParam).y > frame.bottom) {
                    if (!(applicationWindow->window_flags & 0x80400) &&
                        applicationWindow->min.x == applicationWindow->max.x &&
                        applicationWindow->min.x)
                        return HTBOTTOM;
                    if (!(applicationWindow->window_flags & 0x80400) &&
                        applicationWindow->min.y == applicationWindow->max.y &&
                        applicationWindow->min.y)
                        return HTLEFT;
                    return HTBOTTOMLEFT;
                }
                if (x > frame.right && MAKEPOINTS(lParam).y < frame.top) {
                    if (!(applicationWindow->window_flags & 0x80400) &&
                        applicationWindow->min.x == applicationWindow->max.x &&
                        applicationWindow->min.x)
                        return HTTOP;
                    if (!(applicationWindow->window_flags & 0x80400) &&
                        applicationWindow->min.y == applicationWindow->max.y &&
                        applicationWindow->min.y)
                        return HTRIGHT;
                    return HTTOPRIGHT;
                }
                if (x > frame.right && MAKEPOINTS(lParam).y > frame.bottom) {
                    if (!(applicationWindow->window_flags & 0x80400) &&
                        applicationWindow->min.x == applicationWindow->max.x &&
                        applicationWindow->min.x)
                        return HTBOTTOM;
                    if (!(applicationWindow->window_flags & 0x80400) &&
                        applicationWindow->min.y == applicationWindow->max.y &&
                        applicationWindow->min.y)
                        return HTRIGHT;
                    return HTBOTTOMRIGHT;
                }
                if (x < frame.left) {
                    if ((applicationWindow->window_flags & 0x80400) ||
                        applicationWindow->min.x != applicationWindow->max.x ||
                        !applicationWindow->min.x)
                        return HTLEFT;
                } else if (x > frame.right) {
                    if ((applicationWindow->window_flags & 0x80400) ||
                        applicationWindow->min.x != applicationWindow->max.x ||
                        !applicationWindow->min.x)
                        return HTRIGHT;
                } else if (MAKEPOINTS(lParam).y < frame.top) {
                    if ((applicationWindow->window_flags & 0x80400) ||
                        applicationWindow->min.y != applicationWindow->max.y ||
                        !applicationWindow->min.y)
                        return HTTOP;
                } else if (MAKEPOINTS(lParam).y > frame.bottom) {
                    if ((applicationWindow->window_flags & 0x80400) ||
                        applicationWindow->min.y != applicationWindow->max.y ||
                        !applicationWindow->min.y)
                        return HTBOTTOM;
                }
            }
            // Dragging anywhere else moves the window.
            return HTCAPTION;
        }
        break;
    case WM_NCLBUTTONDOWN:
    case WM_LBUTTONDOWN:
        if (wParam == HTCLIENT || wParam == HTCAPTION) {
            if (applicationWindow->window_flags & 0x40000000)
                SetActiveWindow(data->floating);
            else
                DispatchApplicationEvent(0x20007, (LPARAM)applicationWindow);
        }
        break;
    case WM_NCRBUTTONDOWN:
    case WM_RBUTTONDOWN:
        ClientToScreen(window, point);
        TrackAppWindowContextMenu(applicationWindow, point, APP_WINDOW_MENU_WINDOW);
        break;
    case WM_APP_WINDOW_HELP:
        return -1;
    }
    return DefWindowProcA(window, message, wParam, lParam);
}

// Delivers an app window message to the mouse rectangle under the pointer, or
// to the captured rectangle during a drag. Returns the record when the
// message was handled.
// Original: COMBATFS.EXE 0x00407bc0
// FUNCTION: COMBATFS 0x00407bc0
void* DispatchMouseSenseInput(void* record, void* context)
{
    MouseSenseRecord* sense = (MouseSenseRecord*)record;
    AppWindowInput* input = (AppWindowInput*)context;
    MOUSERECT* rectangle;
    MouseRectangleState* state;
    PIXPOINT relative;

    if (PtInRect(&sense->rectangle, input->point)) {
        if (!g_capturedMouseRectangle) {
            // The innermost parent containing the point selects the group, then
            // its last child containing the point.
            int selected = 0;
            int index;
            for (index = 0; sense->mouse[index].rect_type != MOUSE_RECT_EOL; ++index) {
                if (sense->mouse[index].rect_type == MOUSE_RECT_PARENT) {
                    state = (MouseRectangleState*)sense->mouse[index].api_data;
                    if (PtInRect(&state->rectangle, input->point))
                        selected = index;
                }
            }
            state = (MouseRectangleState*)sense->mouse[selected].api_data;
            relative.x = input->point.x - state->rectangle.left;
            relative.y = input->point.y - state->rectangle.top;
            for (index = selected + 1; sense->mouse[index].rect_type != MOUSE_RECT_END_PARENT; ++index) {
                if (sense->mouse[index].rect_type == MOUSE_RECT_CHILD) {
                    // Retail keeps the last tested state in EBP for the
                    // repeat check at 0x004081da, even when the hit misses.
                    state = (MouseRectangleState*)sense->mouse[index].api_data;
                    if (PtInRect(&state->rectangle, input->point))
                        selected = index;
                } else if (sense->mouse[index].rect_type == MOUSE_RECT_PARENT) {
                    index += CountMouseRectangleGroup(sense->mouse + index + 1);
                }
            }
            rectangle = sense->mouse + selected;
        } else {
            rectangle = g_capturedMouseRectangle;
            state = (MouseRectangleState*)rectangle->api_data;
            relative.x = input->point.x - state->rectangle.left;
            relative.y = input->point.y - state->rectangle.top;
        }

        if (input->message != WM_NCHITTEST) {
            input->data->cursor = NULL;
            if (rectangle->cursor != CURSOR_NONE) {
                switch (rectangle->cursor) {
                case CURSOR_NORMAL:
                    input->data->cursor = LoadCursorA(NULL, IDC_ARROW);
                    break;
                case CURSOR_DOWNARROW:
                case CURSOR_LEFTARROW:
                    input->data->cursor = LoadCursorA(g_instance, MAKEINTRESOURCEA(0x68));
                    break;
                case CURSOR_UPARROW:
                case CURSOR_RIGHTARROW:
                    input->data->cursor = LoadCursorA(g_instance, MAKEINTRESOURCEA(0x67));
                    break;
                case CURSOR_HAND:
                case CURSOR_CROSSHAIR:
                    input->data->cursor = LoadCursorA(g_instance, MAKEINTRESOURCEA(0x66));
                    break;
                }
                SetCursor(input->data->cursor);
            }
        }

        switch (input->message) {
        case WM_NCHITTEST:
            if (rectangle->mouse_flags)
                return record;
            break;
        case WM_RBUTTONDOWN:
            if (rectangle->mouse_flags & MOUSE_RIGHTDRAG)
                g_capturedMouseRectangle = rectangle;
            if (rectangle->mouse_flags & MOUSE_RIGHTSINGLE) {
                if (rectangle->event_id)
                    PostApplicationCommand(rectangle->event_id, 0);
                else if (rectangle->mouse_function)
                    rectangle->mouse_function(&relative, MOUSE_RIGHTSINGLE);
                if ((rectangle->mouse_flags & MOUSE_DOWN_REPEAT) && !g_repeatedInputMessage.window) {
                    g_capturedMouseRectangle = rectangle;
                    MoveMemoryBlock(&g_repeatedInputMessage, input, sizeof(g_repeatedInputMessage));
                    g_inputRepeatDelay = 18;
                    g_inputRepeatInterval = 1;
                }
                return record;
            }
            if (rectangle->mouse_flags & (MOUSE_RIGHTDOUBLE | MOUSE_RIGHTDRAG))
                break;
            // A right click that the rectangle does not handle opens its help.
        case WM_NCRBUTTONDOWN:
            {
                TTHITTESTINFOA hit;
                input->point.x = input->data->imageToClientX * input->point.x >> 16;
                input->point.y = input->data->imageToClientY * input->point.y >> 16;
                hit.hwnd = input->window;
                hit.pt = input->point;
                hit.ti.cbSize = sizeof(hit.ti);
                if (!SendMessageA(input->data->tooltip, TTM_HITTESTA, 0, (LPARAM)&hit))
                    break;
                g_mouseSenseHelpPoint = input->point;
                g_mouseSenseHelpContext = (DWORD)hit.ti.lpszText;
                ClientToScreen(input->window, &input->point);
                TrackAppWindowContextMenu(input->applicationWindow, &input->point,
                    APP_WINDOW_MENU_MOUSE_SENSE);
                return record;
            }
        case WM_RBUTTONDBLCLK:
            if (rectangle->mouse_flags & MOUSE_RIGHTDOUBLE) {
                if (rectangle->event_id)
                    PostApplicationCommand(rectangle->event_id, 0);
                else if (rectangle->mouse_function)
                    rectangle->mouse_function(&relative, MOUSE_RIGHTDOUBLE);
                return record;
            }
            break;
        case WM_RBUTTONUP:
            if (rectangle->mouse_flags & MOUSE_RIGHTRELEASE) {
                if (rectangle->event_id)
                    PostApplicationCommand(rectangle->event_id, 0);
                else if (rectangle->mouse_function)
                    rectangle->mouse_function(&relative, MOUSE_RIGHTRELEASE);
            }
            g_capturedMouseRectangle = NULL;
            FillMemoryBlock(&g_repeatedInputMessage, 0, sizeof(g_repeatedInputMessage));
            g_inputRepeatDelay = 0;
            g_inputRepeatInterval = 0;
            return NULL;
        case WM_LBUTTONDOWN:
            if (rectangle->mouse_flags & MOUSE_LEFTDRAG)
                g_capturedMouseRectangle = rectangle;
            if (rectangle->mouse_flags & MOUSE_LEFTSINGLE) {
                if (rectangle->event_id)
                    PostApplicationCommand(rectangle->event_id, 0);
                else if (rectangle->mouse_function)
                    rectangle->mouse_function(&relative, MOUSE_LEFTSINGLE);
                if ((rectangle->mouse_flags & MOUSE_DOWN_REPEAT) && !g_repeatedInputMessage.window) {
                    g_capturedMouseRectangle = rectangle;
                    MoveMemoryBlock(&g_repeatedInputMessage, input, sizeof(g_repeatedInputMessage));
                    g_inputRepeatDelay = 18;
                    g_inputRepeatInterval = 1;
                }
                return record;
            }
            break;
        case WM_LBUTTONDBLCLK:
            if (rectangle->mouse_flags & MOUSE_LEFTDOUBLE) {
                if (rectangle->event_id)
                    PostApplicationCommand(rectangle->event_id, 0);
                else if (rectangle->mouse_function)
                    rectangle->mouse_function(&relative, MOUSE_LEFTDOUBLE);
                return record;
            }
            break;
        case WM_LBUTTONUP:
            if (rectangle->mouse_flags & MOUSE_LEFTRELEASE) {
                if (rectangle->event_id)
                    PostApplicationCommand(rectangle->event_id, 0);
                else if (rectangle->mouse_function)
                    rectangle->mouse_function(&relative, MOUSE_LEFTRELEASE);
            }
            g_capturedMouseRectangle = NULL;
            FillMemoryBlock(&g_repeatedInputMessage, 0, sizeof(g_repeatedInputMessage));
            g_inputRepeatDelay = 0;
            g_inputRepeatInterval = 0;
            return NULL;
        case WM_MBUTTONDOWN:
            if (rectangle->mouse_flags & MOUSE_MIDDLEDRAG)
                g_capturedMouseRectangle = rectangle;
            if (rectangle->mouse_flags & MOUSE_MIDDLESINGLE) {
                if (rectangle->event_id)
                    PostApplicationCommand(rectangle->event_id, 0);
                else if (rectangle->mouse_function)
                    rectangle->mouse_function(&relative, MOUSE_MIDDLESINGLE);
                if ((rectangle->mouse_flags & MOUSE_DOWN_REPEAT) && !g_repeatedInputMessage.window) {
                    g_capturedMouseRectangle = rectangle;
                    MoveMemoryBlock(&g_repeatedInputMessage, input, sizeof(g_repeatedInputMessage));
                    g_inputRepeatDelay = 18;
                    g_inputRepeatInterval = 1;
                }
                return record;
            }
            break;
        case WM_MBUTTONDBLCLK:
            if (rectangle->mouse_flags & MOUSE_MIDDLEDOUBLE) {
                if (rectangle->event_id)
                    PostApplicationCommand(rectangle->event_id, 0);
                else if (rectangle->mouse_function)
                    rectangle->mouse_function(&relative, MOUSE_MIDDLEDOUBLE);
                return record;
            }
            break;
        case WM_MBUTTONUP:
            if (rectangle->mouse_flags & MOUSE_MIDDLERELEASE) {
                if (rectangle->event_id)
                    PostApplicationCommand(rectangle->event_id, 0);
                else if (rectangle->mouse_function)
                    rectangle->mouse_function(&relative, MOUSE_MIDDLERELEASE);
            }
            g_capturedMouseRectangle = NULL;
            FillMemoryBlock(&g_repeatedInputMessage, 0, sizeof(g_repeatedInputMessage));
            g_inputRepeatDelay = 0;
            g_inputRepeatInterval = 0;
            return NULL;
        case WM_MOUSEMOVE:
            if (g_capturedMouseRectangle) {
                // Leaving the captured rectangle stops an auto-repeat.
                if (!PtInRect(&state->rectangle, input->point) && g_repeatedInputMessage.window) {
                    g_capturedMouseRectangle = NULL;
                    FillMemoryBlock(&g_repeatedInputMessage, 0, sizeof(g_repeatedInputMessage));
                    g_inputRepeatDelay = 0;
                    g_inputRepeatInterval = 0;
                    return record;
                }
                if ((input->wParam & MK_LBUTTON) && (rectangle->mouse_flags & MOUSE_LEFTDRAG)) {
                    if (rectangle->mouse_function)
                        rectangle->mouse_function(&relative, MOUSE_LEFTDRAG);
                } else if ((input->wParam & MK_MBUTTON) && (rectangle->mouse_flags & MOUSE_MIDDLEDRAG)) {
                    if (rectangle->mouse_function)
                        rectangle->mouse_function(&relative, MOUSE_MIDDLEDRAG);
                } else if ((input->wParam & MK_RBUTTON) && (rectangle->mouse_flags & MOUSE_RIGHTDRAG)) {
                    if (rectangle->mouse_function)
                        rectangle->mouse_function(&relative, MOUSE_RIGHTDRAG);
                }
                return record;
            }
            if ((rectangle->mouse_flags & MOUSE_MOVE) && rectangle->mouse_function) {
                rectangle->mouse_function(&relative, MOUSE_MOVE);
                return record;
            }
            break;
        case WM_APP_WINDOW_KEY:
            if ((rectangle->mouse_flags & MOUSE_KEY) && rectangle->mouse_function) {
                rectangle->mouse_function(&relative, MOUSE_KEY);
                return record;
            }
            break;
        case WM_APP_WINDOW_HELP:
            strcpy(g_sharedText, g_executableDirectory);
            strcat(g_sharedText, "help\\cfs.HLP");
            ShowApplicationHelp(g_mainWindow, g_sharedText, HELP_CONTEXTPOPUP, g_mouseSenseHelpContext);
            g_mouseSenseHelpContext = 0;
            g_mouseSenseHelpPoint.y = 0;
            g_mouseSenseHelpPoint.x = 0;
            return record;
        }
    }
    return NULL;
}

// Returns the number of entries in a mouse rectangle group, including nested
// groups and the closing MOUSE_RECT_END_PARENT entry.
// Original: COMBATFS.EXE 0x00408410
// FUNCTION: COMBATFS 0x00408410
int CountMouseRectangleGroup(MOUSERECT* rectangles)
{
    int index = 0;
    while (rectangles[index].rect_type != MOUSE_RECT_END_PARENT) {
        if (rectangles[index].rect_type == MOUSE_RECT_PARENT)
            index += CountMouseRectangleGroup(rectangles + index + 1);
        ++index;
    }
    return index + 1;
}

// Shows one of the context menus at a screen position. The application is
// paused while the menu runs unless it already was in another modal state.
// Original: COMBATFS.EXE 0x00408460
// FUNCTION: COMBATFS 0x00408460
void TrackAppWindowContextMenu(AWIND* window, POINT* point, int menu)
{
    AppWindowData* data = (AppWindowData*)window->api_data;
    if (window->window_flags & 0x20000)
        return;
    SetHardwarePresentationActive(FALSE);
    if (!g_applicationMode) {
        g_applicationMode = 2;
        DispatchApplicationEvent(0x20002, 0);
    }
    if (menu == APP_WINDOW_MENU_WINDOW) {
        if (window->window_type == WINDOW_TYPE_VIEW)
            TrackPopupMenu(g_viewContextMenu, 0, point->x, point->y, 0, data->child, NULL);
        else
            TrackPopupMenu(g_windowContextMenu, 0, point->x, point->y, 0, data->child, NULL);
    } else if (menu == APP_WINDOW_MENU_MOUSE_SENSE) {
        TrackPopupMenu(g_mouseSenseContextMenu, 0, point->x, point->y, 0, data->child, NULL);
    }
    if (g_applicationMode == 2) {
        DispatchApplicationEvent(0x20003, 0);
        g_applicationMode = 0;
        g_applicationResetFrameTime = TRUE;
    }
    SetHardwarePresentationActive(TRUE);
}
