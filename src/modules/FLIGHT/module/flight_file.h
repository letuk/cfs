#ifndef FLIGHT_FLIGHT_FILE_H
#define FLIGHT_FLIGHT_FILE_H

#include "module/imports.h"

// The type comes first in this order, unlike in FlightFile.
typedef struct FlightReference {
    FILETYPE type;
    char path[MAX_PATH];
} FlightReference;
typedef char CheckFlightReference[sizeof(FlightReference) == 0x108 ? 1 : -1];

// Printed as "%d.%d.%d" in the AppVersion entry.
typedef struct FlightVersion {
    int major;
    int minor;
    int build;
} FlightVersion;

// Header of a flight file. Its [Main] section is transferred relative to this record.
typedef struct FlightFile {
    char title[MAX_PATH];
    char description[0x800];
    FlightVersion applicationVersion;
    int flightVersion;
    char path[MAX_PATH];
    FILETYPE type;
} FlightFile;
typedef char CheckFlightFile[offsetof(FlightFile, applicationVersion) == 0x904 &&
    offsetof(FlightFile, flightVersion) == 0x910 && offsetof(FlightFile, path) == 0x914 &&
    offsetof(FlightFile, type) == 0xa18 && sizeof(FlightFile) == 0xa1c ? 1 : -1];

// Element of the lists that UtilityLinkage::findFlights allocates.
struct FoundFlight {
    char title[0x100];
    char description[0x400];
    char details[0x400]; // +0x500, unused by FLIGHT.
    char path[MAX_PATH]; // +0x900
    int editable; // Zero for entries of the first folder.
    int unknowna08[9];
};
typedef char CheckFoundFlight[offsetof(FoundFlight, path) == 0x900 &&
    offsetof(FoundFlight, editable) == 0xa04 && sizeof(FoundFlight) == 0xa2c ? 1 : -1];

// Selects how UTIL.DLL interprets FlightVariable::location.
typedef enum VariableStorage {
    VARIABLE_DIRECT = 1, // Address.
    VARIABLE_GLOBAL = 2, // Offset in GLOBAL.
    VARIABLE_RECORD = 3 // Offset in the record passed along.
} VariableStorage;

// FlightVariable::format, from the dispatch tables of UTIL.DLL at 0x20aa1a40.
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

// Format numbers of NUMERIC.DLL, see FMT_ in src/modules/NUMERIC.
enum {
    NUMBER_FIXED32 = 0x01,
    NUMBER_HEIGHT_FEET = 0x06,
    NUMBER_LENGTH_FEET = 0x0a,
    NUMBER_TRUE_HEADING = 0x0e,
    NUMBER_COM_FREQUENCY = 0x12,
    NUMBER_ZOOM = 0x13,
    NUMBER_POSITION_FEET = 0x16,
    NUMBER_TRANSPONDER = 0x19,
    NUMBER_SMALL_FIXED32 = 0x1c,
    NUMBER_LENGTH_METERS = 0x1d,
    NUMBER_THREE_DIGITS = 0x21,
    NUMBER_PRESSURE_INCHES = 0x25,
    NUMBER_NAV_FREQUENCY = 0x32,
    NUMBER_NAUTICAL_MILES = 0x33,
    NUMBER_LENGTH = 0x3a,
    NUMBER_DISTANCE_METERS = 0x40,
    NUMBER_TRUE_COURSE = 0x4b,
    NUMBER_MAGNETIC_COURSE = 0x4c,
    NUMBER_PERCENT7 = 0x51,
    NUMBER_PERCENT14 = 0x53,
    NUMBER_PERCENT15 = 0x54,
    NUMBER_PERCENT16 = 0x55,
    NUMBER_PERCENT23 = 0x56,
    NUMBER_PERCENT32 = 0x59,
    NUMBER_PERCENT_SIGNED14 = 0x5a,
    NUMBER_FIXED3X2_WORD = 0x5b,
    NUMBER_LONGITUDE_SECONDS = 0x5c,
    NUMBER_LATITUDE_SECONDS = 0x5d
};

typedef void (*VariableConverter)(void* value, char* text, int parse);

struct VariableName {
    int value; // -1 in the last element.
    const char* name;
};

typedef enum VariableSource {
    VARIABLE_MISSING = 0,
    VARIABLE_FROM_FILE = 1,
    VARIABLE_FROM_OVERRIDE = 2
} VariableSource;

// One entry of a section. A table ends with a zero name.
struct FlightVariable {
    const char* name;
    const void* location;
    VariableStorage storage;
    VariableFormat format;
    const void* conversion;
    VariableSource source; // Set by the load functions.
};
typedef char CheckFlightVariable[sizeof(FlightVariable) == 0x18 ? 1 : -1];

#endif
