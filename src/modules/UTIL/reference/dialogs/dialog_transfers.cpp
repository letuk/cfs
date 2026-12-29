// A dialog field links a control in the parameter block to a variable or callback.
// The first five control kinds have a status word before the value.

#include <string.h>
extern "C" {
#include "module/imports.h"
#include "dialogs/dialog_fields.h"
}

namespace {

enum ControlKind {
    Flag, Choice, Value, Control3, Edit, BareFlag, BareChoice, BareInt, Text
};

enum FieldFormat {
    Number = 0x1000, Copy = 0x2000, Callback = 0x2001,
    FlagInt = 0x2002, EditText = 0x200e,
    ByteBit = 0x41100000, WordBit = 0x42200000, DwordBit = 0x44400000
};

enum Action { Show, Store, Check };
typedef int (*FieldCallback)(int control, void* dialog, int action);

struct DialogControl {
    int status;
    unsigned value;
};

unsigned char checkedValue[32];

// Original: UTIL.DLL 0x20aa2924
void RelocateFields(DialogField* fields, int count)
{
    for (int i = 0; i < count; ++i) {
        DialogField& field = fields[i];
        if (field.global == 1) {
            field.variable = (char*)ImportTable.global.state + (unsigned)field.variable;
            field.global = 0;
        }
    }
}

// Reconstruction helper. Each group lists the dword, word and byte in that order.
int ValueSize(const DialogField& field)
{
    const int sizes[] = { 4, 2, 1 };
    return sizes[field.format - FlagInt - 3 * field.control];
}

struct BitField {
    unsigned mask;
    int size;
    int index;
};

// Reconstruction helper. The first single-bit mask wins, even if it is too wide.
BitField DecodeBit(unsigned format, int control)
{
    const unsigned bases[] = { ByteBit, WordBit, DwordBit };
    // A zero mask leaves the previous result intact, initially the control number.
    BitField bit = { 0, 0, control };
    for (int i = 0; i < 3; ++i) {
        bit.mask = format - bases[i];
        if (!bit.mask)
            break;

        bit.index = 0;
        for (unsigned n = bit.mask; n > 1; n >>= 1)
            ++bit.index;
        if ((bit.mask & (bit.mask - 1)) == 0) {
            int size = 1 << i;
            if (bit.index < size * 8)
                bit.size = size;
            break;
        }
    }
    return bit;
}

// Original: UTIL.DLL 0x20aa29b3 (ReadFlag)
// Original: UTIL.DLL 0x20aa2a2b (StoreBit)
// Original: UTIL.DLL 0x20aa2ad1 (ReadChoice)
// Original: UTIL.DLL 0x20aa2b2f (ReadValueControl)
// Original: UTIL.DLL 0x20aa2b8d (ReadControl3)
// Original: UTIL.DLL 0x20aa2d15 (StoreFlagInt)
// Original: UTIL.DLL 0x20aa2d42 (StoreFlagWord)
// Original: UTIL.DLL 0x20aa2d70 (StoreFlagByte)
// Original: UTIL.DLL 0x20aa2d9d (StoreChoiceInt)
// Original: UTIL.DLL 0x20aa2dca (StoreChoiceWord)
// Original: UTIL.DLL 0x20aa2df8 (StoreChoiceByte)
// Original: UTIL.DLL 0x20aa2e25 (StoreValueInt)
// Original: UTIL.DLL 0x20aa2e55 (StoreValueWord)
// Original: UTIL.DLL 0x20aa2e86 (StoreValueByte)
// Original: UTIL.DLL 0x20aa2eb6 (StoreControl3Int)
// Original: UTIL.DLL 0x20aa2ee6 (StoreControl3Word)
// Original: UTIL.DLL 0x20aa2f17 (StoreControl3Byte)
void StoreValue(const DialogField& field, unsigned value, int checkOnly)
{
    if (field.control == Flag && (unsigned)field.format >= ByteBit) {
        // Bit flags change even during validation. Only 1 sets the bit.
        BitField bit = DecodeBit(field.format, field.control);
        if (bit.size) {
            unsigned data = 0;
            memcpy(&data, field.variable, bit.size);
            if (value == 1)
                data |= bit.mask;
            else
                data &= ~bit.mask;
            memcpy(field.variable, &data, bit.size);
        }
    } else if (checkOnly != 1) {
        memcpy(field.variable, &value, ValueSize(field));
    }
}

// Original: UTIL.DLL 0x20aa2beb (ReadEdit)
int ReadEdit(const DialogField& field, char* text, int checkOnly)
{
    if (field.format == EditText) {
        // Plain text is copied even during validation.
        ImportTable.api.link->string_copy((char*)field.variable, text);
        return 0;
    }
    void* target = checkOnly ? checkedValue : field.variable;
    return ImportTable.numeric.link->parseValue(text, field.format - Number, target);
}

// Original: UTIL.DLL 0x20aa2fe7 (WriteFlag)
// Original: UTIL.DLL 0x20aa3057 (ShowBit)
// Original: UTIL.DLL 0x20aa310f (WriteChoice)
// Original: UTIL.DLL 0x20aa3168 (WriteValueControl)
// Original: UTIL.DLL 0x20aa31c1 (WriteControl3)
// Original: UTIL.DLL 0x20aa32ba (WriteBareFlag)
// Original: UTIL.DLL 0x20aa3312 (WriteBareChoice)
// Original: UTIL.DLL 0x20aa3353 (WriteBareInt)
// Original: UTIL.DLL 0x20aa3423 (ShowBareBit)
// Original: UTIL.DLL 0x20aa34d3 (ShowFlagInt)
// Original: UTIL.DLL 0x20aa34f9 (ShowFlagWord)
// Original: UTIL.DLL 0x20aa3520 (ShowFlagByte)
// Original: UTIL.DLL 0x20aa3547 (ShowChoiceInt)
// Original: UTIL.DLL 0x20aa356d (ShowChoiceWord)
// Original: UTIL.DLL 0x20aa3594 (ShowChoiceByte)
// Original: UTIL.DLL 0x20aa35bb (ShowValueInt)
// Original: UTIL.DLL 0x20aa35e1 (ShowValueWord)
// Original: UTIL.DLL 0x20aa3608 (ShowValueByte)
// Original: UTIL.DLL 0x20aa362f (ShowControl3Int)
// Original: UTIL.DLL 0x20aa3655 (ShowControl3Word)
// Original: UTIL.DLL 0x20aa367c (ShowControl3Byte)
int ShowValue(const DialogField& field, unsigned& value)
{
    if ((field.control == Flag || field.control == BareFlag) &&
        (unsigned)field.format >= ByteBit) {
        BitField bit = DecodeBit(field.format, field.control);
        // An invalid mask leaves the value alone and returns the last bit index.
        if (!bit.size)
            return bit.index;
        unsigned data = 0;
        memcpy(&data, field.variable, bit.size);
        value = (data & bit.mask) != 0;
        return 0;
    }
    if (field.control >= BareFlag) {
        if (field.format == Copy) {
            value = (unsigned)field.variable;
            return field.control;
        }
        value = *(unsigned*)field.variable;
        return value;
    }
    value = 0;
    memcpy(&value, field.variable, ValueSize(field));
    return field.control;
}

// Original: UTIL.DLL 0x20aa321a (WriteEdit)
// Original: UTIL.DLL 0x20aa3394 (WriteText)
int ShowText(const DialogField& field, char* text)
{
    if (field.format == (field.control == Edit ? EditText : Copy))
        return (int)ImportTable.api.link->string_copy(text, (char*)field.variable);
    return (int)ImportTable.numeric.link->formatValue(field.variable, field.format - Number, text);
}

// Original: UTIL.DLL 0x20aa2cb0 (UnusedReadStub)
void UnusedReadStub()
{
}

// Original: UTIL.DLL 0x20aa2fda (UnusedWriteStub)
void* UnusedWriteStub(DialogField*, void* dialog)
{
    return dialog;
}

} // namespace

// Original: UTIL.DLL 0x20aa2956
// Original: UTIL.DLL 0x20aa2cb1 (IgnoreControl5)
// Original: UTIL.DLL 0x20aa2cca (IgnoreControl6)
// Original: UTIL.DLL 0x20aa2ce3 (IgnoreControl7)
// Original: UTIL.DLL 0x20aa2cfc (IgnoreControl8)
int ReadDialogFields(DialogField* fields, int count, void* dialog, int checkOnly)
{
    RelocateFields(fields, count);
    int errors = 0;
    for (int i = 0; i < count; ++i) {
        const DialogField& field = fields[i];
        if (field.control >= BareFlag)
            continue;

        DialogControl* control = (DialogControl*)((char*)dialog + field.offset);
        if (field.format == Callback) {
            FieldCallback callback = (FieldCallback)field.variable;
            errors |= callback(field.control, dialog, checkOnly == 1 ? Check : Store);
        } else if (field.control == Edit) {
            control->status = ReadEdit(field, (char*)control->value, checkOnly);
            errors |= control->status;
        } else {
            StoreValue(field, control->value, checkOnly);
            control->status = 0;
        }
    }
    return errors != 0;
}

// Original: UTIL.DLL 0x20aa2fa4
int WriteDialogFields(DialogField* fields, int count, void* dialog)
{
    RelocateFields(fields, count);
    // The last handler supplies the result. With no fields it is undefined in retail.
    int result = 0;
    for (int i = 0; i < count; ++i) {
        const DialogField& field = fields[i];
        unsigned* slot = (unsigned*)((char*)dialog + field.offset);
        unsigned* value = field.control < BareFlag ? slot + 1 : slot;
        if (field.format == Callback) {
            FieldCallback callback = (FieldCallback)field.variable;
            result = callback(field.control, dialog, Show);
        } else if (field.control == Edit || field.control == Text) {
            result = ShowText(field, (char*)*value);
        } else {
            result = ShowValue(field, *value);
        }
        if (field.control < BareFlag)
            *slot = 0;
    }
    return result;
}

// Original: UTIL.DLL 0x20aa36b0
// Original: UTIL.DLL 0x20aa36f7 (CopyNothing)
// Original: UTIL.DLL 0x20aa36f8 (CopyByte)
// Original: UTIL.DLL 0x20aa3701 (CopyByteToWord)
// Original: UTIL.DLL 0x20aa370f (CopySignedByteToWord)
// Original: UTIL.DLL 0x20aa371d (CopyByteToDword)
// Original: UTIL.DLL 0x20aa372d (CopySignedByteToDword)
// Original: UTIL.DLL 0x20aa373d (CopyString)
// Original: UTIL.DLL 0x20aa374a (CopyWordToByte)
// Original: UTIL.DLL 0x20aa3756 (CopyWord)
// Original: UTIL.DLL 0x20aa3765 (CopyWordToDword)
// Original: UTIL.DLL 0x20aa3773 (CopySignedWordToDword)
// Original: UTIL.DLL 0x20aa3781 (CopyDwordToByte)
// Original: UTIL.DLL 0x20aa378c (CopyDwordToWord)
// Original: UTIL.DLL 0x20aa379a (CopyDword)
// Original: UTIL.DLL 0x20aa37a7 (CopyFixed48)
void TransferFields(const void* source, const FieldTransfer* fields, int count)
{
    enum { Byte, Word, Dword, Fixed48 };
    enum { TargetFixed48 = 6, String = 7 };
    const unsigned char* input = (const unsigned char*)source;
    for (int i = 0; i < count; ++i) {
        const FieldTransfer& field = fields[i];
        unsigned char* output = (unsigned char*)field.target;
        // Unsupported pairs consume no input.
        if (field.sourceType == Fixed48 && field.targetType == TargetFixed48) {
            for (int j = 0; j < field.count; ++j) {
                // The packed record omits the two bytes of padding.
                SIF48* target = (SIF48*)output;
                memcpy(&target->f, input, sizeof(target->f));
                memcpy(&target->i, input + 2, sizeof(target->i));
                input += 6;
                output += sizeof(SIF48);
            }
        } else if (field.sourceType == Byte && field.targetType == String) {
            for (int s = 0; s < field.count; ++s) {
                while ((*output++ = *input++) != 0)
                    ;
            }
        } else if (field.sourceType < Fixed48 && field.targetType < TargetFixed48) {
            int sourceSize = 1 << field.sourceType;
            int targetSize = 1 << (field.targetType / 2);
            for (int k = 0; k < field.count; ++k) {
                unsigned value = 0;
                memcpy(&value, input, sourceSize);
                if (field.targetType & 1) {
                    if (field.sourceType == Byte)
                        value = (signed char)value;
                    else if (field.sourceType == Word)
                        value = (short)value;
                }
                memcpy(output, &value, targetSize);
                input += sourceSize;
                output += targetSize;
            }
        }
    }
}
