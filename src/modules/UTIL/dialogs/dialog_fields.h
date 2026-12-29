#ifndef UTIL_DIALOG_FIELDS_H
#define UTIL_DIALOG_FIELDS_H

// Connects a control in the parameter block of a dialog with a variable.
typedef struct DialogField {
    int control; // Kind of the control at the offset.
    int offset; // Position of the control in the dialog block.
    int format; // Type of the variable, 0x10xx for text converted by NUMERIC.
    void* variable;
    int global; // 1: variable is an offset in GLOBAL. The functions relocate it and clear this member.
} DialogField;
typedef char CheckDialogField[sizeof(DialogField) == 0x14 ? 1 : -1];

// Run of values to copy from a packed record. The types select the conversion.
typedef struct FieldTransfer {
    int count;
    int sourceType;
    int targetType;
    void* target;
} FieldTransfer;
typedef char CheckFieldTransfer[sizeof(FieldTransfer) == 0x10 ? 1 : -1];

// Assembler, dialogs/read_fields.asm, write_fields.asm and transfer_fields.asm
int ReadDialogFields(DialogField* fields, int count, void* dialog, int checkOnly); // 0x20aa2956
int WriteDialogFields(DialogField* fields, int count, void* dialog); // 0x20aa2fa4
void TransferFields(const void* source, const FieldTransfer* fields, int count); // 0x20aa36b0

#endif
