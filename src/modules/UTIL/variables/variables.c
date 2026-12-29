#include <stdio.h>
#include "module/functions.h"

static void* VariableAddress(const FlightVariable* variable, void* record);

// Original: UTIL.DLL 0x20aa1020
// FUNCTION: UTIL 0x20aa1020
int LoadVariables(const char* section, FlightVariable* variables, void* record, const char* path, FILETYPE type)
{
    int i;
    if (variables && ImportTable.api.link->configuration_section_exists_private((char*)section, (char*)path, type)) {
        for (i = 0; variables[i].name; ++i)
            LoadVariable(section, &variables[i], record, path, type);
        return 0;
    }
    return -1;
}

// Original: UTIL.DLL 0x20aa1090
// FUNCTION: UTIL 0x20aa1090
int SaveVariables(const char* section, FlightVariable* variables, void* record, const char* path, FILETYPE type)
{
    int i;
    if (variables) {
        for (i = 0; variables[i].name; ++i)
            SaveVariable(section, &variables[i], record, path, type);
        return 0;
    }
    return -1;
}

// Original: UTIL.DLL 0x20aa10e0
// FUNCTION: UTIL 0x20aa10e0
int LoadVariable(const char* section, FlightVariable* variable, void* record, const char* path, FILETYPE type)
{
    int result = -1;
    if (variable) {
        void* value = VariableAddress(variable, record);
        variable->source = VARIABLE_MISSING;
        result = ReadValue(section, variable->name, value, variable->format, variable->conversion, path, type);
        if (result != -1)
            variable->source = VARIABLE_FROM_FILE;
    }
    return result;
}

// Original: UTIL.DLL 0x20aa1130
// FUNCTION: UTIL 0x20aa1130
int SaveVariable(const char* section, FlightVariable* variable, void* record, const char* path, FILETYPE type)
{
    if (variable) {
        void* value = VariableAddress(variable, record);
        return WriteValue(section, variable->name, value, variable->format, variable->conversion, path, type);
    }
    return -1;
}

// Original: UTIL.DLL 0x20aa1170
// FUNCTION: UTIL 0x20aa1170
int ReadValue(const char* section, const char* keyword, void* value, VariableFormat format,
    const void* conversion, const char* path, FILETYPE type)
{
    char text[1024] = { 0 };
    // Retail leaves this uninitialized and uses it even if a narrow read fails.
    unsigned long number;
    int comparison;

    if (!ImportTable.api.link->configuration_keyword_exists_private((char*)section, (char*)keyword, (char*)path, type))
        return -1;

    switch (format) {
    case 0:
        break;
    case VARIABLE_CALLBACK:
        ImportTable.api.link->configuration_string_get_private((char*)section, (char*)keyword, text, sizeof(text), (char*)path, type);
        ((VariableConverter)conversion)(value, text, 1);
        return 0;
    case VARIABLE_TEXT:
        ImportTable.api.link->configuration_string_get_private((char*)section, (char*)keyword, value, (unsigned)conversion, (char*)path, type);
        return 0;
    case VARIABLE_CHAR:
        ImportTable.api.link->configuration_int_get_private((char*)section, (char*)keyword, &number, (char*)path, type);
        *(unsigned char*)value = (unsigned char)number;
        return 0;
    case VARIABLE_SHORT:
        ImportTable.api.link->configuration_int_get_private((char*)section, (char*)keyword, &number, (char*)path, type);
        *(unsigned short*)value = (unsigned short)number;
        return 0;
    case VARIABLE_INT:
        ImportTable.api.link->configuration_int_get_private((char*)section, (char*)keyword, value, (char*)path, type);
        return 0;
    case VARIABLE_BOOL_CHAR:
        ImportTable.api.link->configuration_string_get_private((char*)section, (char*)keyword, text, sizeof(text), (char*)path, type);
        if (!ImportTable.api.link->string_compare_ignore_case(text, "TRUE")) {
            *(unsigned char*)value = 1;
            return 0;
        }
        if ((comparison = ImportTable.api.link->string_compare_ignore_case(text, "FALSE")) == 0) {
            *(unsigned char*)value = comparison;
            return 0;
        }
        comparison = ImportTable.api.link->string_compare(text, "0");
        if (comparison)
            *(unsigned char*)value = 1;
        else
            *(unsigned char*)value = 0;
        return 0;
    case VARIABLE_BOOL_SHORT:
        ImportTable.api.link->configuration_string_get_private((char*)section, (char*)keyword, text, sizeof(text), (char*)path, type);
        if (!ImportTable.api.link->string_compare_ignore_case(text, "TRUE")) {
            *(unsigned short*)value = 1;
            return 0;
        }
        if ((comparison = ImportTable.api.link->string_compare_ignore_case(text, "FALSE")) == 0) {
            *(unsigned short*)value = comparison;
            return 0;
        }
        *(unsigned short*)value = (unsigned short)(ImportTable.api.link->string_compare(text, "0") != 0);
        return 0;
    case VARIABLE_BOOL_INT:
        ImportTable.api.link->configuration_string_get_private((char*)section, (char*)keyword, text, sizeof(text), (char*)path, type);
        if (!ImportTable.api.link->string_compare_ignore_case(text, "TRUE")) {
            *(unsigned int*)value = 1;
            return 0;
        }
        if ((comparison = ImportTable.api.link->string_compare_ignore_case(text, "FALSE")) == 0) {
            *(unsigned int*)value = comparison;
            return 0;
        }
        *(unsigned int*)value = (unsigned int)(ImportTable.api.link->string_compare(text, "0") != 0);
        return 0;
    case VARIABLE_FLAG_CHAR:
        ImportTable.api.link->configuration_string_get_private((char*)section, (char*)keyword, text, sizeof(text), (char*)path, type);
        if (!ImportTable.api.link->string_compare_ignore_case(text, "TRUE")) {
            *(unsigned char*)value |= (unsigned)conversion;
            return 0;
        }
        if (!ImportTable.api.link->string_compare_ignore_case(text, "FALSE")) {
            *(unsigned char*)value &= ~(unsigned)conversion;
            return 0;
        }
        if (!ImportTable.api.link->string_compare(text, "0")) {
            *(unsigned char*)value &= ~(unsigned)conversion;
            return 0;
        }
        *(unsigned char*)value |= (unsigned)conversion;
        return 0;
    case VARIABLE_FLAG_SHORT:
        ImportTable.api.link->configuration_string_get_private((char*)section, (char*)keyword, text, sizeof(text), (char*)path, type);
        if (!ImportTable.api.link->string_compare_ignore_case(text, "TRUE")) {
            *(unsigned short*)value |= (unsigned)conversion;
            return 0;
        }
        if (!ImportTable.api.link->string_compare_ignore_case(text, "FALSE")) {
            *(unsigned short*)value &= ~(unsigned)conversion;
            return 0;
        }
        if (!ImportTable.api.link->string_compare(text, "0")) {
            *(unsigned short*)value &= ~(unsigned)conversion;
            return 0;
        }
        *(unsigned short*)value |= (unsigned)conversion;
        return 0;
    case VARIABLE_FLAG_INT:
        ImportTable.api.link->configuration_string_get_private((char*)section, (char*)keyword, text, sizeof(text), (char*)path, type);
        if (!ImportTable.api.link->string_compare_ignore_case(text, "TRUE")) {
            *(unsigned int*)value |= (unsigned)conversion;
            return 0;
        }
        if (!ImportTable.api.link->string_compare_ignore_case(text, "FALSE")) {
            *(unsigned int*)value &= ~(unsigned)conversion;
            return 0;
        }
        if (!ImportTable.api.link->string_compare(text, "0")) {
            *(unsigned int*)value &= ~(unsigned)conversion;
            return 0;
        }
        *(unsigned int*)value |= (unsigned)conversion;
        return 0;
    case VARIABLE_HEX_CHAR:
        ImportTable.api.link->configuration_string_get_private((char*)section, (char*)keyword, text, sizeof(text), (char*)path, type);
        sscanf(text, "%x", &number);
        *(unsigned char*)value = (unsigned char)number;
        return 0;
    case VARIABLE_HEX_SHORT:
        ImportTable.api.link->configuration_string_get_private((char*)section, (char*)keyword, text, sizeof(text), (char*)path, type);
        sscanf(text, "%x", &number);
        // Retail truncates the result to a byte before storing the short.
        *(unsigned short*)value = (unsigned char)number;
        return 0;
    case VARIABLE_HEX_INT:
        ImportTable.api.link->configuration_string_get_private((char*)section, (char*)keyword, text, sizeof(text), (char*)path, type);
        sscanf(text, "%x", value);
        return 0;
    case VARIABLE_NAME_CHAR:
        ImportTable.api.link->configuration_string_get_private((char*)section, (char*)keyword, text, sizeof(text), (char*)path, type);
        ConvertName(conversion, (int*)&number, text, 1);
        *(unsigned char*)value = (unsigned char)number;
        return 0;
    case VARIABLE_NAME_SHORT:
        ImportTable.api.link->configuration_string_get_private((char*)section, (char*)keyword, text, sizeof(text), (char*)path, type);
        ConvertName(conversion, (int*)&number, text, 1);
        *(unsigned short*)value = (unsigned short)number;
        return 0;
    case VARIABLE_NAME_INT:
        ImportTable.api.link->configuration_string_get_private((char*)section, (char*)keyword, text, sizeof(text), (char*)path, type);
        ConvertName(conversion, value, text, 1);
        return 0;
    case VARIABLE_DOUBLE:
        ImportTable.api.link->configuration_float_get_private((char*)section, (char*)keyword, value, (char*)path, type);
        return 0;
    case VARIABLE_INT_ARRAY:
        ImportTable.api.link->configuration_int_array_get_private((char*)section, (char*)keyword, value, (unsigned)conversion, (char*)path, type);
        return 0;
    case VARIABLE_DOUBLE_ARRAY:
        ImportTable.api.link->configuration_float_array_get_private((char*)section, (char*)keyword, value, (unsigned)conversion, (char*)path, type);
        return 0;
    case VARIABLE_NUMBER:
        ImportTable.api.link->configuration_string_get_private((char*)section, (char*)keyword, text, sizeof(text), (char*)path, type);
        ImportTable.numeric.link->parseValue(text, (int)conversion, value);
        return 0;
    case VARIABLE_PRINTF:
        ImportTable.api.link->configuration_string_get_private((char*)section, (char*)keyword, text, sizeof(text), (char*)path, type);
        sscanf(text, (const char*)conversion, value);
        break;
    }
    return 0;
}

// Original: UTIL.DLL 0x20aa1aa0
// FUNCTION: UTIL 0x20aa1aa0
int WriteValue(const char* section, const char* keyword, const void* value, VariableFormat format,
    const void* conversion, const char* path, FILETYPE type)
{
    // Retail uses unbounded sprintf for the custom format.
    char text[512];
    int number;

    switch (format) {
    case 0:
        break;
    case VARIABLE_CALLBACK:
        ((VariableConverter)conversion)((void*)value, text, 0);
        ImportTable.api.link->configuration_string_set_private((char*)section, (char*)keyword, text, (char*)path, type);
        return 0;
    case VARIABLE_TEXT:
        ImportTable.api.link->configuration_string_set_private((char*)section, (char*)keyword, (char*)value, (char*)path, type);
        return 0;
    case VARIABLE_CHAR:
        number = *(const unsigned char*)value;
        ImportTable.api.link->configuration_int_set_private((char*)section, (char*)keyword, number, (char*)path, type);
        return 0;
    case VARIABLE_SHORT:
        number = *(const unsigned short*)value;
        ImportTable.api.link->configuration_int_set_private((char*)section, (char*)keyword, number, (char*)path, type);
        return 0;
    case VARIABLE_INT:
        ImportTable.api.link->configuration_int_set_private((char*)section, (char*)keyword, *(const unsigned*)value, (char*)path, type);
        return 0;
    case VARIABLE_BOOL_CHAR:
        if (*(const unsigned char*)value) {
            ImportTable.api.link->configuration_string_set_private((char*)section, (char*)keyword, "True", (char*)path, type);
            return 0;
        }
        ImportTable.api.link->configuration_string_set_private((char*)section, (char*)keyword, "False", (char*)path, type);
        return 0;
    case VARIABLE_BOOL_SHORT:
        if (*(const unsigned short*)value) {
            ImportTable.api.link->configuration_string_set_private((char*)section, (char*)keyword, "True", (char*)path, type);
            return 0;
        }
        ImportTable.api.link->configuration_string_set_private((char*)section, (char*)keyword, "False", (char*)path, type);
        return 0;
    case VARIABLE_BOOL_INT:
        if (*(const unsigned int*)value) {
            ImportTable.api.link->configuration_string_set_private((char*)section, (char*)keyword, "True", (char*)path, type);
            return 0;
        }
        ImportTable.api.link->configuration_string_set_private((char*)section, (char*)keyword, "False", (char*)path, type);
        return 0;
    // The conversion of a flag is its mask. All bits of it have to be set.
    case VARIABLE_FLAG_CHAR:
        if (((unsigned)conversion & *(const unsigned char*)value) == (unsigned)conversion) {
            ImportTable.api.link->configuration_string_set_private((char*)section, (char*)keyword, "True", (char*)path, type);
            return 0;
        }
        ImportTable.api.link->configuration_string_set_private((char*)section, (char*)keyword, "False", (char*)path, type);
        return 0;
    case VARIABLE_FLAG_SHORT:
        if (((unsigned)conversion & *(const unsigned short*)value) == (unsigned)conversion) {
            ImportTable.api.link->configuration_string_set_private((char*)section, (char*)keyword, "True", (char*)path, type);
            return 0;
        }
        ImportTable.api.link->configuration_string_set_private((char*)section, (char*)keyword, "False", (char*)path, type);
        return 0;
    case VARIABLE_FLAG_INT:
        if (((unsigned)conversion & *(const unsigned int*)value) == (unsigned)conversion) {
            ImportTable.api.link->configuration_string_set_private((char*)section, (char*)keyword, "True", (char*)path, type);
            return 0;
        }
        ImportTable.api.link->configuration_string_set_private((char*)section, (char*)keyword, "False", (char*)path, type);
        return 0;
    case VARIABLE_HEX_CHAR:
        number = *(const unsigned char*)value;
        sprintf(text, "%x", number);
        ImportTable.api.link->configuration_string_set_private((char*)section, (char*)keyword, text, (char*)path, type);
        return 0;
    case VARIABLE_HEX_SHORT:
        number = *(const unsigned short*)value;
        sprintf(text, "%x", number);
        ImportTable.api.link->configuration_string_set_private((char*)section, (char*)keyword, text, (char*)path, type);
        return 0;
    case VARIABLE_HEX_INT:
        sprintf(text, "%x", *(const unsigned*)value);
        ImportTable.api.link->configuration_string_set_private((char*)section, (char*)keyword, text, (char*)path, type);
        return 0;
    case VARIABLE_NAME_CHAR:
        number = *(const unsigned char*)value;
        ConvertName(conversion, &number, text, 0);
        ImportTable.api.link->configuration_string_set_private((char*)section, (char*)keyword, text, (char*)path, type);
        return 0;
    case VARIABLE_NAME_SHORT:
        number = *(const unsigned short*)value;
        ConvertName(conversion, &number, text, 0);
        ImportTable.api.link->configuration_string_set_private((char*)section, (char*)keyword, text, (char*)path, type);
        return 0;
    case VARIABLE_NAME_INT:
        ConvertName(conversion, (int*)value, text, 0);
        ImportTable.api.link->configuration_string_set_private((char*)section, (char*)keyword, text, (char*)path, type);
        return 0;
    case VARIABLE_DOUBLE:
        ImportTable.api.link->configuration_float_set_private((char*)section, (char*)keyword, *(const double*)value, (char*)path, type);
        return 0;
    case VARIABLE_INT_ARRAY:
        ImportTable.api.link->configuration_int_array_set_private((char*)section, (char*)keyword, (unsigned long*)value, (unsigned)conversion, (char*)path, type);
        return 0;
    case VARIABLE_DOUBLE_ARRAY:
        ImportTable.api.link->configuration_float_array_set_private((char*)section, (char*)keyword, (double*)value, (unsigned)conversion, (char*)path, type);
        return 0;
    case VARIABLE_NUMBER:
        ImportTable.numeric.link->formatValue(value, (int)conversion, text);
        ImportTable.api.link->configuration_string_set_private((char*)section, (char*)keyword, text, (char*)path, type);
        return 0;
    case VARIABLE_PRINTF:
        sprintf(text, (const char*)conversion, *(const unsigned*)value);
        ImportTable.api.link->configuration_string_set_private((char*)section, (char*)keyword, text, (char*)path, type);
        break;
    }
    return 0;
}

// Original: UTIL.DLL 0x20aa1fc0
// FUNCTION: UTIL 0x20aa1fc0
void ConvertName(const VariableName* names, int* value, char* text, int parse)
{
    int i;
    // The first entry supplies the default. The last matching entry wins.
    if (parse) {
        *value = names[0].value;
        for (i = 0; names[i].name; ++i) {
            if (!ImportTable.api.link->string_compare_ignore_case(text, (char*)names[i].name))
                *value = names[i].value;
        }
    } else {
        ImportTable.api.link->string_copy(text, (char*)names[0].name);
        for (i = 0; names[i].name; ++i) {
            if (names[i].value == *value)
                ImportTable.api.link->string_copy(text, (char*)names[i].name);
        }
    }
}

// Original: UTIL.DLL 0x20aa2060
// FUNCTION: UTIL 0x20aa2060
static void* VariableAddress(const FlightVariable* variable, void* record)
{
    // The location holds either a direct address or a byte offset.
    unsigned offset = (unsigned)variable->location;
    unsigned base = variable->storage;
    switch (base) {
    case 0:
    case VARIABLE_DIRECT:
        return (void*)offset;
    case VARIABLE_GLOBAL:
        return (char*)ImportTable.global.state + offset;
    case VARIABLE_RECORD:
        base = (unsigned)record;
        break;
    }
    // Unknown storage codes also reach the addition with the code as the base.
    return (void*)(offset + base);
}
