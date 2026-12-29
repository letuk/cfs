#include "sound/wave_cache.h"
#include "adventure/program.h"
#include "module/imports.h"
#include "sound/sound.h"
#include "triggers/triggers.h"

// Sounds of a program on the CD are copied to the disk while it runs. To find their names, the
// code is walked once from start to end without executing it.

// First bytes of the values in an expression
typedef enum OperandKind {
    OPERAND_END,
    OPERAND_LIST, // Several values and operators up to OPERAND_END
    OPERAND_OPERATOR,
    OPERAND_SHORT,
    OPERAND_INTEGER,
    OPERAND_DOUBLE,
    OPERAND_NOTHING,
    OPERAND_STRING, // Offset
    OPERAND_VARIABLE
} OperandKind;

// Items of DISPLAY and PRINT
typedef enum PrintItem {
    PRINT_END,
    PRINT_LINE_END,
    PRINT_TEXT,
    PRINT_NUMBER,
    PRINT_FORMATTED_NUMBER
} PrintItem;

#define WEEKDAY_RATE 100

unsigned char* SkipText(unsigned char* code);
unsigned char* SkipNothing(unsigned char* code);
unsigned char* SkipByte(unsigned char* code);
unsigned char* SkipTarget(unsigned char* code);
unsigned char* SkipIf(unsigned char* code);
unsigned char* SkipFourExpressions(unsigned char* code);
unsigned char* SkipNext(unsigned char* code);
unsigned char* SkipPrintItems(unsigned char* code);
unsigned char* SkipTargetList(unsigned char* code);
unsigned char* SkipExpressionAndTarget(unsigned char* code);
unsigned char* SkipWait(unsigned char* code);
unsigned char* SkipThreeExpressions(unsigned char* code);
unsigned char* SkipArea(unsigned char* code);
unsigned char* SkipCloudLayer(unsigned char* code);
unsigned char* SkipWindLayer(unsigned char* code);
unsigned char* SkipTemperatureLayer(unsigned char* code);
unsigned char* SkipTwoExpressions(unsigned char* code);
unsigned char* SkipKeys(unsigned char* code);
unsigned char* SkipRate(unsigned char* code);
unsigned char* SkipExpressionAndTwoTargets(unsigned char* code);
unsigned char* SkipEdge(unsigned char* code);
unsigned char* SkipChange(unsigned char* code);
unsigned char* SkipSound(unsigned char* code);

typedef unsigned char* (*SkipFunction)(unsigned char* code);

// In the order of g_statements
// GLOBAL: ADVDRV 0x2061b338
SkipFunction g_skipOperands[] = {
    SkipNothing, SkipTarget, SkipIf, SkipFourExpressions, SkipNext, SkipTarget, SkipNothing, SkipTargetList,
    SkipTargetList, SkipTwoExpressions, SkipTarget, SkipTarget, SkipExpressionAndTarget, SkipPrintItems,
    SkipSound, 0, SkipPrintItems, SkipWait, SkipNothing, SkipNothing, SkipNothing, SkipNothing,
    SkipThreeExpressions, SkipNothing, SkipText, SkipNothing, SkipArea, SkipFourExpressions, SkipCloudLayer,
    SkipWindLayer, SkipTemperatureLayer, SkipTwoExpressions, SkipExpression, SkipByte, SkipPrintItems,
    SkipThreeExpressions, SkipExpression, SkipKeys, SkipText, SkipRate, SkipExpressionAndTwoTargets,
    SkipEdge, SkipChange, SkipTarget, SkipText, SkipTarget
};

// No code uses these 8 bytes in front of the static variables. The type is a guess.
// GLOBAL: ADVDRV 0x2061ba88
double g_unusedA88 = 0.0;

// GLOBAL: ADVDRV 0x2061ba90
static int g_isCopying = 0;

// Each of these functions returns the address behind the operands of a statement.
// Original: ADVDRV.DLL 0x206182e0
// FUNCTION: ADVDRV 0x206182e0
unsigned char* SkipText(unsigned char* code)
{
    while (*code++)
        ;
    return code;
}

// Original: ADVDRV.DLL 0x20618300
// FUNCTION: ADVDRV 0x20618300
unsigned char* SkipNothing(unsigned char* code)
{
    return code;
}

// Original: ADVDRV.DLL 0x20618310
// FUNCTION: ADVDRV 0x20618310
unsigned char* SkipByte(unsigned char* code)
{
    return code + 1;
}

// Original: ADVDRV.DLL 0x20618320
// FUNCTION: ADVDRV 0x20618320
unsigned char* SkipTarget(unsigned char* code)
{
    return code + 4;
}

// Original: ADVDRV.DLL 0x20618330
// FUNCTION: ADVDRV 0x20618330
unsigned char* SkipExpression(unsigned char* code)
{
    int isLast = TRUE;

    if (*code == OPERAND_LIST) {
        isLast = FALSE;
        ++code;
    }
    do {
        switch (*code++) {
        case OPERAND_OPERATOR:
            ++code;
            break;
        case OPERAND_DOUBLE:
            code += 8;
            break;
        case OPERAND_INTEGER:
        case OPERAND_STRING:
            code += 4;
            break;
        case OPERAND_SHORT:
        case OPERAND_VARIABLE:
            code += 2;
            break;
        case OPERAND_END:
            isLast = TRUE;
            break;
        }
    } while (!isLast);
    return code;
}

// Original: ADVDRV.DLL 0x206183a0
// FUNCTION: ADVDRV 0x206183a0
unsigned char* SkipIf(unsigned char* code)
{
    return SkipExpression(code + 4);
}

// Original: ADVDRV.DLL 0x206183b0
// FUNCTION: ADVDRV 0x206183b0
unsigned char* SkipFourExpressions(unsigned char* code)
{
    code = SkipExpression(code);
    code = SkipExpression(code);
    code = SkipExpression(code);
    code = SkipExpression(code);
    return code;
}

// Original: ADVDRV.DLL 0x206183d0
// FUNCTION: ADVDRV 0x206183d0
unsigned char* SkipNext(unsigned char* code)
{
    return SkipExpression(code + 20);
}

// Original: ADVDRV.DLL 0x206183e0
// FUNCTION: ADVDRV 0x206183e0
unsigned char* SkipPrintItems(unsigned char* code)
{
    unsigned char item;
    int isLast = FALSE;

    do {
        item = *code++;
        switch (item) {
        case PRINT_END:
            isLast = TRUE;
            break;
        case PRINT_TEXT:
            code = SkipText(code);
            break;
        case PRINT_NUMBER:
        case PRINT_FORMATTED_NUMBER:
            code = SkipExpression(code);
            break;
        }
    } while (!isLast);
    return code;
}

// Original: ADVDRV.DLL 0x20618440
// FUNCTION: ADVDRV 0x20618440
unsigned char* SkipTargetList(unsigned char* code)
{
    unsigned char count = *code++;

    return SkipExpression(code) + count * 4;
}

// Original: ADVDRV.DLL 0x20618470
// FUNCTION: ADVDRV 0x20618470
unsigned char* SkipExpressionAndTarget(unsigned char* code)
{
    code = SkipExpression(code);
    return code + 4;
}

// Original: ADVDRV.DLL 0x20618480
// FUNCTION: ADVDRV 0x20618480
unsigned char* SkipWait(unsigned char* code)
{
    code = SkipExpression(code);
    return code + 1;
}

// Original: ADVDRV.DLL 0x20618490
// FUNCTION: ADVDRV 0x20618490
unsigned char* SkipThreeExpressions(unsigned char* code)
{
    code = SkipExpression(code);
    code = SkipExpression(code);
    code = SkipExpression(code);
    return code;
}

// Original: ADVDRV.DLL 0x206184b0
// FUNCTION: ADVDRV 0x206184b0
unsigned char* SkipArea(unsigned char* code)
{
    code = SkipText(code);
    code = SkipExpression(code);
    code = SkipExpression(code);
    code = SkipExpression(code);
    code = SkipExpression(code);
    return code;
}

// Original: ADVDRV.DLL 0x206184e0
// FUNCTION: ADVDRV 0x206184e0
unsigned char* SkipCloudLayer(unsigned char* code)
{
    code = SkipExpression(code);
    if (*code++) {
        code = SkipExpression(code);
        code = SkipExpression(code);
        ++code;
        code = SkipExpression(code);
        code = SkipExpression(code);
        code = SkipExpression(code);
        code = SkipExpression(code);
    }
    return code;
}

// Original: ADVDRV.DLL 0x20618520
// FUNCTION: ADVDRV 0x20618520
unsigned char* SkipWindLayer(unsigned char* code)
{
    code = SkipExpression(code);
    if (*code++) {
        code = SkipExpression(code);
        code = SkipExpression(code);
        ++code;
        code = SkipExpression(code);
        code = SkipExpression(code);
        code = SkipExpression(code);
    }
    return code;
}

// Original: ADVDRV.DLL 0x20618560
// FUNCTION: ADVDRV 0x20618560
unsigned char* SkipTemperatureLayer(unsigned char* code)
{
    code = SkipExpression(code);
    if (*code++) {
        code = SkipExpression(code);
        code = SkipExpression(code);
        code = SkipExpression(code);
    }
    return code;
}

// Original: ADVDRV.DLL 0x20618590
// FUNCTION: ADVDRV 0x20618590
unsigned char* SkipTwoExpressions(unsigned char* code)
{
    code = SkipExpression(code);
    code = SkipExpression(code);
    return code;
}

// Original: ADVDRV.DLL 0x206185b0
// FUNCTION: ADVDRV 0x206185b0
unsigned char* SkipKeys(unsigned char* code)
{
    unsigned char count;

    if (*code++) {
        count = *code++;
        while (count--)
            code = SkipExpression(code);
    }
    return code;
}

// Original: ADVDRV.DLL 0x206185f0
// FUNCTION: ADVDRV 0x206185f0
unsigned char* SkipRate(unsigned char* code)
{
    if (*code++ != WEEKDAY_RATE)
        code = SkipExpression(code);
    return code;
}

// Original: ADVDRV.DLL 0x20618610
// FUNCTION: ADVDRV 0x20618610
unsigned char* SkipExpressionAndTwoTargets(unsigned char* code)
{
    code = SkipExpression(code);
    return code + 8;
}

// Original: ADVDRV.DLL 0x20618620
// FUNCTION: ADVDRV 0x20618620
unsigned char* SkipEdge(unsigned char* code)
{
    code = SkipExpression(code);
    return code + 16;
}

// Original: ADVDRV.DLL 0x20618630
// FUNCTION: ADVDRV 0x20618630
unsigned char* SkipChange(unsigned char* code)
{
    code = SkipExpression(code);
    return code + 12;
}

// The only one that does something: it copies the sound from the CD, unless it is found, or
// removes its copy.
// Original: ADVDRV.DLL 0x20618640
// FUNCTION: ADVDRV 0x20618640
unsigned char* SkipSound(unsigned char* code)
{
    char otherPath[0x100];
    char path[0x100];

    if (g_isCopying) {
        FindSoundFile((char*)code, path);
        if (!path[0]) {
            ImportTable.api.link->file_path_make(path, 0, g_cacheDirectory, (char*)code);
            ImportTable.api.link->file_path_make(otherPath, 0, g_sourceWaveDirectory, (char*)code);
            ImportTable.api.link->file_copy(path, TYPE_SOUND, otherPath, TYPE_SOUND);
            ImportTable.api.link->file_attributes_set(1, path, TYPE_SOUND);
        }
    } else {
        ImportTable.api.link->file_path_make(otherPath, 0, g_cacheDirectory, (char*)code);
        if (!ImportTable.api.link->file_exist(otherPath, TYPE_SOUND))
            ImportTable.api.link->file_delete(otherPath, TYPE_SOUND);
    }
    return SkipText(code);
}

// Reconstruction-only inline helper.
__inline SkipFunction GetSkipFunction(unsigned char statement)
{
    return g_skipOperands[statement];
}

// Retail does not check the statement. An unknown one calls whatever follows the table.
// Original: ADVDRV.DLL 0x20618750
// FUNCTION: ADVDRV 0x20618750
void WalkProgram(void)
{
    unsigned char* next = g_program;

    if ((unsigned)(next - g_program) < g_header.variablesOffset) {
        do {
            unsigned char statement = *next++;
            SkipFunction skip = GetSkipFunction(statement);

            next = skip(next);
        } while ((unsigned)(next - g_program) < g_header.variablesOffset);
    }
}

// Copies the sounds of the program, or removes the copies.
// Original: ADVDRV.DLL 0x206187a0
// FUNCTION: ADVDRV 0x206187a0
void UpdateWaveCache(int copy)
{
    unsigned long isEnabled = TRUE;

    ImportTable.api.link->configuration_int_get("APL", "CACHE_WAV_FILES", &isEnabled);
    if (g_program && isEnabled) {
        g_isCopying = copy;
        WalkProgram();
    }
}
