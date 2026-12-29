#ifndef BGL_EDIT_SCENERY_SOURCE_H
#define BGL_EDIT_SCENERY_SOURCE_H

#include "tool/layout_tool.h"
#include "scenery/object_templates.h"
#include "scenery/scenery_commands.h"

extern AFILE* g_sourceFile; // 0x206ae64c, assembler source of the scenery
extern AFILE* g_objectListFile; // 0x206ae650, list of the objects

void WriteScenerySource(int size);
void WriteDword(unsigned value, char* comment);
void WriteWord(unsigned short value, char* comment);
void WriteHexDwords(unsigned* values, unsigned count, char* comment);
void WriteLatitudeBand(LatitudeBand* band, unsigned index);
void AppendArgument(char* line, unsigned short value, int format, char* separator);
void AppendObjectLabel(char* line, unsigned band, unsigned offset);
void AppendAsmHex(char* line, unsigned value, unsigned digits);
void WriteSourceLine(char* line);
void WriteObjectLine(char* line);
void WriteLine(char* line, AFILE* file);

#endif
