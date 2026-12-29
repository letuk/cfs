#include "lists/string_list.h"
#include "module/imports.h"

StringNode* CreateStringNode(char* text); // 0x206032c0
void DestroyStringNode(StringNode* node); // 0x20603320

// A list starts with a node that holds the empty string and stays in front.
// Original: ACONTAIN.DLL 0x206031c0
// FUNCTION: ACONTAIN 0x206031c0
void CreateStringList(StringNode** list)
{
    // STRING: ACONTAIN 0x20605650
    *list = CreateStringNode("");
}

// Original: ACONTAIN.DLL 0x206031e0
// FUNCTION: ACONTAIN 0x206031e0
void DestroyStringList(StringNode** list)
{
    StringNode* node = *list;
    StringNode* next;

    while (node) {
        next = node->next;
        DestroyStringNode(node);
        node = next;
    }
    *list = NULL;
}

// Returns the shared copy of a text.
// Original: ACONTAIN.DLL 0x20603210
// FUNCTION: ACONTAIN 0x20603210
char* AddString(StringNode* list, char* text)
{
    StringNode* first = list;
    StringNode* node;

    for (list = list->next; list; list = list->next) {
        if (ImportTable.api.link->string_compare(list->text, text) == 0) {
            ++list->references;
            return list->text;
        }
    }
    node = CreateStringNode(text);
    node->next = first->next;
    first->next = node;
    return node->text;
}

// Original: ACONTAIN.DLL 0x20603270
// FUNCTION: ACONTAIN 0x20603270
void RemoveString(StringNode* list, char* text)
{
    StringNode* previous = list;
    StringNode* node;

    for (node = previous->next; node; node = node->next) {
        if (ImportTable.api.link->string_compare(node->text, text) == 0) {
            if (--node->references == 0) {
                previous->next = node->next;
                DestroyStringNode(node);
            }
            return;
        }
        previous = node;
    }
}

// Original: ACONTAIN.DLL 0x206032c0
// FUNCTION: ACONTAIN 0x206032c0
StringNode* CreateStringNode(char* text)
{
    StringNode* node;
    unsigned size = ImportTable.api.link->string_length(text) + offsetof(StringNode, text) + 1;

    ImportTable.api.link->memory_alloc(1, size, (void**)&node, 0);
    node->next = NULL;
    node->references = 1;
    ImportTable.api.link->string_copy(node->text, text);
    return node;
}

// Original: ACONTAIN.DLL 0x20603320
// FUNCTION: ACONTAIN 0x20603320
void DestroyStringNode(StringNode* node)
{
    ImportTable.api.link->memory_free((void**)&node);
}
