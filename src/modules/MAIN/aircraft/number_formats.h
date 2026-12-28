#ifndef MAIN_NUMBER_FORMATS_H
#define MAIN_NUMBER_FORMATS_H

// Format numbers of NUMERIC.DLL used by the aircraft dialogs, added to
// DIALOG_NUMBER in field tables. The names follow from the variables they
// convert. FORMAT_TRIMMED removes leading zeros when a number is written.
typedef enum NumberFormat {
    FORMAT_WORD = 0x00,
    FORMAT_BYTE = 0x0c,
    FORMAT_ANGLE = 0x0e,
    FORMAT_VERTICAL_SPEED = 0x0f,
    FORMAT_LONGITUDE = 0x14,
    FORMAT_LATITUDE = 0x15,
    FORMAT_LONG = 0x1a,
    FORMAT_MACH = 0x1c,
    FORMAT_SPEED = 0x21,
    FORMAT_DISTANCE = 0x22,
    FORMAT_INCHES = 0x24,
    FORMAT_MILLIBARS = 0x25,
    FORMAT_ALTITUDE = 0x3f,
    FORMAT_AIRSPEED = 0x40,
    FORMAT_HEADING = 0x4b,
    FORMAT_TRIMMED = 0x10000
} NumberFormat;

// Values of GLOBAL::units_of_measure. Both metric settings use liters and
// kilograms, but only the second one uses meters for altitudes.
typedef enum UnitsOfMeasure {
    UNITS_ENGLISH = 0,
    UNITS_METRIC_FEET = 1,
    UNITS_METRIC_METERS = 2
} UnitsOfMeasure;

#endif
