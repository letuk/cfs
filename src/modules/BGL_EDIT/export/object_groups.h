#ifndef BGL_EDIT_OBJECT_GROUPS_H
#define BGL_EDIT_OBJECT_GROUPS_H

#include "tool/layout_tool.h"

void AddGroupToScenery(char* section, GroundPosition* position, unsigned heading);
void AddObjectsToTemplates(char* name);
unsigned FindFreeGroup(void);
void AppendNumber(char* text, const void* value, int format);
void AppendHex(char* text, unsigned value);
int UpdateRadii(void);

#endif
