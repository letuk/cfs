#ifndef MAIN_NUMERIC_FORMAT_H
#define MAIN_NUMERIC_FORMAT_H

// Formats of NUMERIC.DLL used by the dialogs of this module. The names are
// inferred from the text and variables they convert.
typedef enum NumericFormat {
    NUMERIC_ZOOM = 0x13,
    NUMERIC_LONGITUDE = 0x14,
    NUMERIC_LATITUDE = 0x15,
    NUMERIC_TRANSPONDER = 0x19,
    NUMERIC_NAV_FREQUENCY = 0x32,
    NUMERIC_ALTITUDE = 0x38,
    NUMERIC_LENGTH = 0x3a, // Meters or feet, depending on the unit setting.
    NUMERIC_COURSE = 0x4b,
    NUMERIC_TRIMMED = 0x10000 // Output without leading zeros, ignored for input.
} NumericFormat;

// Limits passed to NUMERIC.DLL +0x24. Only the numbers are used by the parser.
// The texts are placeholders in the retail image.
typedef struct NumericRange {
    int minimum;
    int maximum;
    char minimumText[16];
    char maximumText[16];
} NumericRange;
typedef char CheckNumericRange[sizeof(NumericRange) == 0x28 ? 1 : -1];

#endif
