#include "menus.h"
#include "application/application_state.h"
#include "graphics/display.h"
#include "application/events.h"
#include "memory/memory.h"
#include "resources/resources.h"
#include "resources/strings.h"
#include "window_mode.h"
#include <string.h>

// GLOBAL: COMBATFS 0x0041c4c8
MENUITEM g_menuRoot[2] = {
    {0, 0, 0, 0, NULL, NULL},
    {0, MENUITEM_END_ID, 0, 0, NULL, NULL},
};

// GLOBAL: COMBATFS 0x0041c4f0
BOOL g_menuBarRedrawEnabled = TRUE;

// Original: COMBATFS.EXE 0x0040ea30
// FUNCTION: COMBATFS 0x0040ea30
ULONG CreateApplicationMenu(MENUITEM* items)
{
    if (g_mainMenu)
        return -1;
    BuildMenuTree(&g_menuRoot[0].Child, (HMENU*)&g_menuRoot[0].APIData, items, TRUE);
    g_mainMenu = (HMENU)g_menuRoot[0].APIData;
    if ((g_fullscreenMode && !g_fullscreenMenuHidden) || (!g_fullscreenMode && !g_menuDisabled))
        SetMenu(g_mainWindow, (HMENU)g_menuRoot[0].APIData);
    return 0;
}

// Original: COMBATFS.EXE 0x0040eaa0
// FUNCTION: COMBATFS 0x0040eaa0
ULONG DestroyApplicationMenu()
{
    if (!g_menuRoot[0].Child)
        return -1;
    if (IsWindow(g_mainWindow))
        SetMenu(g_mainWindow, NULL);
    DestroyMenu(g_mainMenu);
    FreeMenuTree(&g_menuRoot[0].Child, &g_mainMenu);
    return 0;
}

// Original: COMBATFS.EXE 0x0040eaf0
// FUNCTION: COMBATFS 0x0040eaf0
ULONG AppendMenuEntry(unsigned short parentId, unsigned short menuId, ULONG stringId, ULONG flags)
{
    MENUITEM item;
    memset(&item, 0, sizeof(item));
    item.ParentID = parentId;
    item.MenuID = menuId;
    item.StringID = stringId;
    item.Flags = flags;
    MENUITEM* parent = FindMenuItem(g_menuRoot, parentId);
    if (!parent)
        return -1;
    parent->Child = InsertMenuItems(parent->Child, 1, &item, MENUITEM_END_ID);
    if (!parent->Child)
        return -1;
    RebuildApplicationMenu();
    return 0;
}

// Original: COMBATFS.EXE 0x0040eb80
// FUNCTION: COMBATFS 0x0040eb80
ULONG AppendMenuEntries(unsigned short parentId, MENUITEM* items)
{
    MENUITEM* parent = FindMenuItem(g_menuRoot, parentId);
    if (!parent)
        return -1;
    parent->Child = InsertMenuItems(parent->Child, CountMenuItems(items) - 1, items, MENUITEM_END_ID);
    if (!parent->Child)
        return -1;
    RebuildApplicationMenu();
    return 0;
}

// Original: COMBATFS.EXE 0x0040ebe0
// FUNCTION: COMBATFS 0x0040ebe0
ULONG InsertMenuEntry(unsigned short beforeId, unsigned short menuId, ULONG stringId, ULONG flags)
{
    MENUITEM* next = FindMenuItem(g_menuRoot, beforeId);
    if (!next)
        return -1;
    MENUITEM* parent = FindMenuItem(g_menuRoot, next->ParentID);
    if (!parent)
        return -1;
    MENUITEM item;
    memset(&item, 0, sizeof(item));
    item.ParentID = parent->MenuID;
    item.MenuID = menuId;
    item.StringID = stringId;
    item.Flags = flags;
    parent->Child = InsertMenuItems(parent->Child, 1, &item, beforeId);
    if (!parent->Child)
        return -1;
    RebuildApplicationMenu();
    return 0;
}

// Original: COMBATFS.EXE 0x0040eca0
// FUNCTION: COMBATFS 0x0040eca0
ULONG InsertMenuEntries(unsigned short beforeId, MENUITEM* items)
{
    MENUITEM* next = FindMenuItem(g_menuRoot, beforeId);
    if (!next)
        return -1;
    MENUITEM* parent = FindMenuItem(g_menuRoot, next->ParentID);
    if (!parent)
        return -1;
    parent->Child = InsertMenuItems(parent->Child, CountMenuItems(items) - 1, items, beforeId);
    if (!parent->Child)
        return -1;
    RebuildApplicationMenu();
    return 0;
}

// Original: COMBATFS.EXE 0x0040ed20
// FUNCTION: COMBATFS 0x0040ed20
ULONG SetMenuEntryAttributes(unsigned short menuId, ULONG flags)
{
    MENUITEM* item = FindMenuItem(g_menuRoot, menuId);
    if (!item)
        return -1;
    MENUITEM* parent = FindMenuItem(g_menuRoot, item->ParentID);
    if (!parent)
        return -1;
    UINT position = FindMenuItemIndex(parent->Child, menuId);
    UINT enable = MF_BYPOSITION | MF_ENABLED;
    if (flags & MENUITEM_DISABLED) {
        enable = MF_BYPOSITION | MF_GRAYED;
        parent->Child[position].Flags |= MENUITEM_DISABLED;
    } else {
        parent->Child[position].Flags &= ~MENUITEM_DISABLED;
    }
    EnableMenuItem((HMENU)parent->APIData, position, enable);
    UINT check = MF_BYPOSITION | MF_UNCHECKED;
    if (flags & MENUITEM_CHECKED) {
        check = MF_BYPOSITION | MF_CHECKED;
        parent->Child[position].Flags |= MENUITEM_CHECKED;
    } else {
        parent->Child[position].Flags &= ~MENUITEM_CHECKED;
    }
    CheckMenuItem((HMENU)parent->APIData, position, check);
    if (g_menuBarRedrawEnabled) {
        // Top-level entries live on the menu bar itself, which is rebuilt.
        if (parent->ParentID == 0)
            RebuildApplicationMenu();
        DrawMenuBar(g_mainWindow);
    }
    return 0;
}

// Original: COMBATFS.EXE 0x0040ee20
// FUNCTION: COMBATFS 0x0040ee20
ULONG GetMenuEntryAttributes(unsigned short menuId, ULONG* flags)
{
    *flags = 0;
    MENUITEM* item = FindMenuItem(g_menuRoot, menuId);
    if (!item)
        return -1;
    *flags = item->Flags;
    return 0;
}

// Original: COMBATFS.EXE 0x0040ee50
// FUNCTION: COMBATFS 0x0040ee50
ULONG DeleteMenuEntry(unsigned short menuId)
{
    MENUITEM* item = FindMenuItem(g_menuRoot, menuId);
    if (!item)
        return -1;
    MENUITEM* parent = FindMenuItem(g_menuRoot, item->ParentID);
    if (!parent)
        return -1;
    // The removed entry's own submenu array is not released, as in retail.
    int index = FindMenuItemIndex(parent->Child, menuId);
    MENUITEM* remaining;
    AllocateMemory(1, CountMenuItems(parent->Child) * sizeof(MENUITEM) - sizeof(MENUITEM),
                   (void**)&remaining, FALSE);
    if (!remaining)
        return -1;
    memcpy(remaining, parent->Child, index * sizeof(MENUITEM));
    memcpy(&remaining[index], &parent->Child[index + 1],
           (CountMenuItems(parent->Child) - index - 1) * sizeof(MENUITEM));
    FreeMemory((void**)&parent->Child);
    parent->Child = remaining;
    RebuildApplicationMenu();
    return 0;
}

// Original: COMBATFS.EXE 0x0040ef40
// FUNCTION: COMBATFS 0x0040ef40
ULONG ReplaceMenuEntryId(unsigned short menuId, unsigned short newId)
{
    MENUITEM* item = FindMenuItem(g_menuRoot, menuId);
    if (!item)
        return -1;
    item->MenuID = newId;
    RebuildApplicationMenu();
    return 0;
}

// Original: COMBATFS.EXE 0x0040ef70
// FUNCTION: COMBATFS 0x0040ef70
ULONG ReplaceMenuEntryText(unsigned short menuId, ULONG stringId)
{
    MENUITEM* item = FindMenuItem(g_menuRoot, menuId);
    if (!item)
        return -1;
    item->StringID = stringId;
    RebuildApplicationMenu();
    return 0;
}

// Original: COMBATFS.EXE 0x0040efa0
// FUNCTION: COMBATFS 0x0040efa0
BOOL MenuEntryExists(unsigned short menuId)
{
    return FindMenuItem(g_menuRoot, menuId) != NULL;
}

// Original: COMBATFS.EXE 0x0040efc0
// FUNCTION: COMBATFS 0x0040efc0
void SuspendMenuBarRedraw()
{
    g_menuBarRedrawEnabled = FALSE;
}

// Original: COMBATFS.EXE 0x0040efd0
// FUNCTION: COMBATFS 0x0040efd0
void ResumeMenuBarRedraw()
{
    g_menuBarRedrawEnabled = TRUE;
    DrawMenuBar(g_mainWindow);
}

// Original: COMBATFS.EXE 0x0040eff0
// FUNCTION: COMBATFS 0x0040eff0
void BuildMenuTree(MENUITEM** items, HMENU* menu, MENUITEM* source, BOOL copy)
{
    *menu = CreateMenu();
    if (copy)
        source = *items = CopyMenuItems(source);
    else
        *items = source;
    for (int i = 0; source[i].MenuID != MENUITEM_END_ID; ++i) {
        UINT itemFlags = 0;
        if (source[i].Child) {
            BuildMenuTree(&source[i].Child, (HMENU*)&source[i].APIData, source[i].Child, copy);
            if (source[i].StringID < 0x10000)
                LoadResourceString(source[i].StringID, g_sharedText, MAX_PATH);
            else
                CopyString(g_sharedText, (const char*)source[i].StringID);
            UINT popupFlags = MF_POPUP;
            if (source[i].Flags & MENUITEM_DISABLED)
                popupFlags = MF_POPUP | MF_GRAYED;
            AppendMenuA(*menu, popupFlags, (UINT)source[i].APIData, g_sharedText);
        } else if (source[i].MenuID == MENUITEM_SEPARATOR_ID) {
            AppendMenuA(*menu, MF_SEPARATOR, 0, NULL);
        } else {
            if (source[i].StringID < 0x10000)
                LoadResourceString(source[i].StringID, g_sharedText, MAX_PATH);
            else
                CopyString(g_sharedText, (const char*)source[i].StringID);
            if (source[i].Flags & MENUITEM_DISABLED)
                itemFlags = MF_GRAYED;
            if (source[i].Flags & MENUITEM_CHECKED)
                itemFlags |= MF_CHECKED;
            AppendMenuA(*menu, itemFlags, source[i].MenuID, g_sharedText);
        }
    }
}

// Original: COMBATFS.EXE 0x0040f110
// FUNCTION: COMBATFS 0x0040f110
void FreeMenuTree(MENUITEM** items, HMENU* menu)
{
    // Retail tests the first entry's submenu for every entry. Later submenus
    // leak when the first entry has none; a later plain entry is then visited
    // with a null array when the first entry does have one.
    MENUITEM* first = *items;
    for (MENUITEM* item = first; item->MenuID != MENUITEM_END_ID; ++item) {
        if (first->Child)
            FreeMenuTree(&item->Child, (HMENU*)&item->APIData);
    }
    FreeMemory((void**)items);
    *menu = NULL;
}

// Original: COMBATFS.EXE 0x0040f160
// FUNCTION: COMBATFS 0x0040f160
void RebuildApplicationMenu()
{
    DestroyMenu(g_mainMenu);
    BuildMenuTree(&g_menuRoot[0].Child, (HMENU*)&g_menuRoot[0].APIData, g_menuRoot[0].Child, FALSE);
    g_mainMenu = (HMENU)g_menuRoot[0].APIData;
    if ((g_fullscreenMode && !g_fullscreenMenuHidden) || (!g_fullscreenMode && !g_menuDisabled))
        SetMenu(g_mainWindow, (HMENU)g_menuRoot[0].APIData);
}

// Original: COMBATFS.EXE 0x0040f1c0
// FUNCTION: COMBATFS 0x0040f1c0
MENUITEM* FindMenuItem(MENUITEM* items, unsigned short menuId)
{
    for (int i = 0; items[i].MenuID != MENUITEM_END_ID; ++i) {
        if (items[i].MenuID == menuId)
            return &items[i];
        if (items[i].Child) {
            MENUITEM* found = FindMenuItem(items[i].Child, menuId);
            if (found)
                return found;
        }
    }
    return NULL;
}

// Original: COMBATFS.EXE 0x0040f220
// FUNCTION: COMBATFS 0x0040f220
int FindMenuItemIndex(MENUITEM* items, unsigned short menuId)
{
    for (int i = 0; items[i].MenuID != MENUITEM_END_ID; ++i) {
        if (items[i].MenuID == menuId)
            return i;
    }
    return -1;
}

// Original: COMBATFS.EXE 0x0040f260
// FUNCTION: COMBATFS 0x0040f260
int CountMenuItems(MENUITEM* items)
{
    int count = 0;
    while (items[count].MenuID != MENUITEM_END_ID)
        ++count;
    return count + 1;
}

// Original: COMBATFS.EXE 0x0040f290
// FUNCTION: COMBATFS 0x0040f290
MENUITEM* CopyMenuItems(MENUITEM* items)
{
    size_t size = CountMenuItems(items) * sizeof(MENUITEM);
    MENUITEM* copy;
    AllocateMemory(1, size, (void**)&copy, FALSE);
    memcpy(copy, items, size);
    return copy;
}

// Original: COMBATFS.EXE 0x0040f2d0
// FUNCTION: COMBATFS 0x0040f2d0
MENUITEM* InsertMenuItems(MENUITEM* items, int count, MENUITEM* inserted, unsigned beforeId)
{
    int total = CountMenuItems(items);
    MENUITEM* result;
    AllocateMemory(1, (total + count) * sizeof(MENUITEM), (void**)&result, FALSE);
    int position = 0;
    while (items[position].MenuID != beforeId) {
        result[position] = items[position];
        ++position;
    }
    memcpy(&result[position], inserted, count * sizeof(MENUITEM));
    int end = position + count;
    for (int i = position; i < end; ++i) {
        if (result[i].Child)
            BuildMenuTree(&result[i].Child, (HMENU*)&result[i].APIData, result[i].Child, TRUE);
    }
    memcpy(&result[end], &items[position], (total - position) * sizeof(MENUITEM));
    FreeMemory((void**)&items);
    return result;
}
