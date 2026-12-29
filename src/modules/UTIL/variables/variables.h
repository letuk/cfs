#ifndef UTIL_VARIABLES_H
#define UTIL_VARIABLES_H

#include "module/imports.h"

// Meaning of FlightVariable::location.
typedef enum VariableStorage {
    VARIABLE_DIRECT = 1, // Address.
    VARIABLE_GLOBAL = 2, // Offset in GLOBAL.
    VARIABLE_RECORD = 3 // Offset in the record passed along.
} VariableStorage;

// FlightVariable::format.
typedef enum VariableFormat {
    VARIABLE_CALLBACK = 1, // conversion is a VariableConverter.
    VARIABLE_TEXT = 2, // conversion is the size of the buffer.
    VARIABLE_CHAR = 3,
    VARIABLE_SHORT = 4,
    VARIABLE_INT = 5,
    VARIABLE_BOOL_CHAR = 6, // Written as True or False.
    VARIABLE_BOOL_SHORT = 7,
    VARIABLE_BOOL_INT = 8,
    VARIABLE_FLAG_CHAR = 9, // conversion is the mask.
    VARIABLE_FLAG_SHORT = 10,
    VARIABLE_FLAG_INT = 11,
    VARIABLE_HEX_CHAR = 12,
    VARIABLE_HEX_SHORT = 13,
    VARIABLE_HEX_INT = 14,
    VARIABLE_NAME_CHAR = 15, // conversion is a table of VariableName.
    VARIABLE_NAME_SHORT = 16,
    VARIABLE_NAME_INT = 17,
    VARIABLE_DOUBLE = 18,
    VARIABLE_INT_ARRAY = 19, // conversion is the number of elements.
    VARIABLE_DOUBLE_ARRAY = 20,
    VARIABLE_NUMBER = 21, // conversion is a format number of NUMERIC.DLL.
    VARIABLE_PRINTF = 22 // conversion is a format string.
} VariableFormat;

typedef void (*VariableConverter)(void* value, char* text, int parse);

typedef struct VariableName {
    int value; // -1 in the last element.
    const char* name;
} VariableName;

typedef enum VariableSource {
    VARIABLE_MISSING = 0,
    VARIABLE_FROM_FILE = 1,
    VARIABLE_FROM_OVERRIDE = 2 // Set by FLIGHT.DLL.
} VariableSource;

// One entry of a section. A table ends with a zero name.
typedef struct FlightVariable {
    const char* name;
    const void* location;
    VariableStorage storage;
    VariableFormat format;
    const void* conversion;
    VariableSource source; // Set by the load functions.
} FlightVariable;
typedef char CheckFlightVariable[sizeof(FlightVariable) == 0x18 ? 1 : -1];

int LoadVariables(const char* section, FlightVariable* variables, void* record, const char* path, FILETYPE type); // 0x20aa1020
int SaveVariables(const char* section, FlightVariable* variables, void* record, const char* path, FILETYPE type); // 0x20aa1090
int LoadVariable(const char* section, FlightVariable* variable, void* record, const char* path, FILETYPE type); // 0x20aa10e0
int SaveVariable(const char* section, FlightVariable* variable, void* record, const char* path, FILETYPE type); // 0x20aa1130
int ReadValue(const char* section, const char* keyword, void* value, VariableFormat format, const void* conversion, const char* path, FILETYPE type); // 0x20aa1170
int WriteValue(const char* section, const char* keyword, const void* value, VariableFormat format, const void* conversion, const char* path, FILETYPE type); // 0x20aa1aa0
void ConvertName(const VariableName* names, int* value, char* text, int parse); // 0x20aa1fc0

#endif
