#ifndef SIM1_CONVERSION_H
#define SIM1_CONVERSION_H

// Shared x87 conversion storage. Mach interpolation uses the low word,
// control forces write a dword, and speed hold stores an eight-byte
// argument before passing it to the airspeed conversion routines.
union ConversionResult {
    double speed;
    int value;
    short low;
};
extern ConversionResult g_conversion;

#endif
