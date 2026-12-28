#ifndef COMBATFS_MENUS_H
#define COMBATFS_MENUS_H

#include <windows.h>
#include <fs6/menu_item.h>

#ifdef __cplusplus
extern "C" {
#endif

// MENUITEM flag bits interpreted by the menu providers (names inferred).
enum
{
    MENUITEM_CHECKED = 0x1,
    MENUITEM_DISABLED = 0x2
};

// MenuID values with reserved meanings in a MENUITEM array.
enum
{
    MENUITEM_SEPARATOR_ID = 1,
    MENUITEM_END_ID = 0xffff
};

// Root record and terminator of the application's menu tree. The root's
// Child field owns the top-level item array and APIData holds the menu bar.
extern MENUITEM g_menuRoot[2];
extern BOOL g_menuBarRedrawEnabled;

// FS6API menu providers.
ULONG CreateApplicationMenu(MENUITEM* items);
ULONG DestroyApplicationMenu();
ULONG AppendMenuEntry(unsigned short parentId, unsigned short menuId, ULONG stringId, ULONG flags);
ULONG AppendMenuEntries(unsigned short parentId, MENUITEM* items);
ULONG InsertMenuEntry(unsigned short beforeId, unsigned short menuId, ULONG stringId, ULONG flags);
ULONG InsertMenuEntries(unsigned short beforeId, MENUITEM* items);
ULONG SetMenuEntryAttributes(unsigned short menuId, ULONG flags);
ULONG GetMenuEntryAttributes(unsigned short menuId, ULONG* flags);
ULONG DeleteMenuEntry(unsigned short menuId);
ULONG ReplaceMenuEntryId(unsigned short menuId, unsigned short newId);
ULONG ReplaceMenuEntryText(unsigned short menuId, ULONG stringId);
BOOL MenuEntryExists(unsigned short menuId);

// Menu-bar redraw suppression around menu-loop events.
void SuspendMenuBarRedraw();
void ResumeMenuBarRedraw();

// Internal tree maintenance.
void BuildMenuTree(MENUITEM** items, HMENU* menu, MENUITEM* source, BOOL copy);
void FreeMenuTree(MENUITEM** items, HMENU* menu);
void RebuildApplicationMenu();
MENUITEM* FindMenuItem(MENUITEM* items, unsigned short menuId);
int FindMenuItemIndex(MENUITEM* items, unsigned short menuId);
int CountMenuItems(MENUITEM* items);
MENUITEM* CopyMenuItems(MENUITEM* items);
MENUITEM* InsertMenuItems(MENUITEM* items, int count, MENUITEM* inserted, unsigned beforeId);

#ifdef __cplusplus
}
#endif

#endif
