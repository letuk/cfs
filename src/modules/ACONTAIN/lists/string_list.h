#ifndef ACONTAIN_STRING_LIST_H
#define ACONTAIN_STRING_LIST_H

// Shared strings with a reference count. The text follows the node.
typedef struct StringNode StringNode;
struct StringNode {
    StringNode* next;
    int references;
    char text[1];
};

void CreateStringList(StringNode** list); // 0x206031c0
void DestroyStringList(StringNode** list); // 0x206031e0
char* AddString(StringNode* list, char* text); // 0x20603210
void RemoveString(StringNode* list, char* text); // 0x20603270

#endif
