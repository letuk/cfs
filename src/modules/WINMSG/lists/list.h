#ifndef WINMSG_LIST_H
#define WINMSG_LIST_H

typedef struct ListNode ListNode;
struct ListNode {
    void* item;
    ListNode* next;
    ListNode* previous;
};

// Doubly linked list between two nodes without items.
typedef struct List {
    ListNode* head;
    ListNode* tail;
} List;

// Frees the item of a node, but not the node.
typedef void (*FreeItem)(ListNode* node);

void CreateList(List* list); // 0x20ae1020
void DestroyList(List* list); // 0x20ae1070
int IsListEmpty(List* list); // 0x20ae10a0
void InsertNode(List* list, ListNode* position, ListNode* node); // 0x20ae10c0
void InsertList(List* list, ListNode* position, List* source); // 0x20ae1100
void RemoveFirstNode(List* list, FreeItem freeItem); // 0x20ae1160
void RemoveNode(List* list, ListNode* node, FreeItem freeItem); // 0x20ae11a0
void ClearList(List* list, FreeItem freeItem); // 0x20ae11f0

#endif
