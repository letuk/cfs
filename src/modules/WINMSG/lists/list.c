#include "lists/list.h"
#include "module/imports.h"

// Original: WINMSG.DLL 0x20ae1020
// FUNCTION: WINMSG 0x20ae1020
void CreateList(List* list)
{
    ImportTable.api.link->memory_alloc(1, sizeof(ListNode), (void**)&list->head, 1);
    ImportTable.api.link->memory_alloc(1, sizeof(ListNode), (void**)&list->tail, 1);
    list->head->next = list->tail;
    list->tail->previous = list->head;
}

// The list has to be empty.
// Original: WINMSG.DLL 0x20ae1070
// FUNCTION: WINMSG 0x20ae1070
void DestroyList(List* list)
{
    ImportTable.api.link->memory_free((void**)&list->head);
    ImportTable.api.link->memory_free((void**)&list->tail);
}

// Original: WINMSG.DLL 0x20ae10a0
// FUNCTION: WINMSG 0x20ae10a0
int IsListEmpty(List* list)
{
    return list->head->next == list->tail;
}

// Inserts a node behind another one, which in an empty list has to be the head.
// Original: WINMSG.DLL 0x20ae10c0
// FUNCTION: WINMSG 0x20ae10c0
void InsertNode(List* list, ListNode* position, ListNode* node)
{
    if (!IsListEmpty(list) || position == list->head) {
        position->next->previous = node;
        node->next = position->next;
        position->next = node;
        node->previous = position;
    }
}

// Moves all nodes of the source behind the position.
// Original: WINMSG.DLL 0x20ae1100
// FUNCTION: WINMSG 0x20ae1100
void InsertList(List* list, ListNode* position, List* source)
{
    if (!IsListEmpty(list) || position == list->head) {
        position->next->previous = source->tail->previous;
        source->tail->previous->next = position->next;
        source->head->next->previous = position;
        position->next = source->head->next;
        source->head->next = source->tail;
        source->tail->previous = source->head;
    }
}

// Original: WINMSG.DLL 0x20ae1160
// FUNCTION: WINMSG 0x20ae1160
void RemoveFirstNode(List* list, FreeItem freeItem)
{
    ListNode* next;

    if (!IsListEmpty(list)) {
        next = list->head->next->next;
        freeItem(list->head->next);
        ImportTable.api.link->memory_free((void**)&list->head->next);
        list->head->next = next;
        next->previous = list->head;
    }
}

// Original: WINMSG.DLL 0x20ae11a0
// FUNCTION: WINMSG 0x20ae11a0
void RemoveNode(List* list, ListNode* node, FreeItem freeItem)
{
    if (!IsListEmpty(list)) {
        node->previous->next = node->next;
        node->next->previous = node->previous;
        freeItem(node);
        ImportTable.api.link->memory_free((void**)&node);
    }
}

// Original: WINMSG.DLL 0x20ae11f0
// FUNCTION: WINMSG 0x20ae11f0
void ClearList(List* list, FreeItem freeItem)
{
    ListNode* next = list->head->next;
    ListNode* node;

    while (next != list->tail) {
        node = next;
        next = next->next;
        freeItem(node);
        ImportTable.api.link->memory_free((void**)&node);
    }
    list->head->next = list->tail;
    list->tail->previous = list->head;
}
