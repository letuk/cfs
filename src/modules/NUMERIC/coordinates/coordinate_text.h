#ifndef NUMERIC_COORDINATE_TEXT_H
#define NUMERIC_COORDINATE_TEXT_H

#include <fs6/fs6api.h>

// Settings read by ModuleInit, also used by the assembler code.
extern char g_decimalPoint;
extern int g_fractionalMinutes; // Zero selects degrees, minutes and seconds.
extern unsigned long g_minuteDigits; // 1 to 4
extern double g_minuteScale; // 10 to the power of g_minuteDigits
extern char g_northLetter;
extern char g_southLetter;
extern char g_eastLetter;
extern char g_westLetter;

void FormatLatitudeMinutes(char* text, const SIF48* latitude); // 0x20a24b20
void FormatLongitudeMinutes(char* text, const ANGL48* longitude); // 0x20a24c20

#endif
