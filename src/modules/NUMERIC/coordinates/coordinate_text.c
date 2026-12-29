#include <math.h>
#include <stdio.h>
#include "coordinates/coordinate_text.h"
#include "module/imports.h"

// The retail conversion subtracts a negative half unit before truncation.
#define ROUNDING_OFFSET (-0.5)

// GLOBAL: NUMERIC 0x20a27050
static const char* minuteFormats[] = {
    "%d* %2.0f'", "%d* %2.1f'", "%d* %2.2f'", "%d* %2.3f'", "%d* %2.4f'"
};

// Original: NUMERIC.DLL 0x20a24b20
// FUNCTION: NUMERIC 0x20a24b20
void FormatLatitudeMinutes(char* text, const SIF48* position)
{
    SIF48 latitude;
    double meters, degrees;
    unsigned long whole, minutes;

    latitude = *position;
    if (!(latitude.i & 0x80000000))
        *text = g_northLetter;
    else
        *text = g_southLetter;
    ImportTable.utilities.link->latitudeToMeters(&meters, position);
    degrees = fabs(meters * (90.0 / 10001750.0));

    whole = (unsigned long)floor(degrees);
    minutes = (unsigned long)(g_minuteScale * ((degrees - whole) * 60.0) - ROUNDING_OFFSET);
    // Carry a rounded 60 minutes into the degrees field.
    if (minutes == (unsigned long)g_minuteScale * 60) {
        minutes -= (unsigned long)g_minuteScale * 60;
        ++whole;
    }
    sprintf(text + 1, minuteFormats[g_minuteDigits], whole, minutes / g_minuteScale);
}

// Original: NUMERIC.DLL 0x20a24c20
// FUNCTION: NUMERIC 0x20a24c20
void FormatLongitudeMinutes(char* text, const ANGL48* position)
{
    ANGL48 longitude;
    double angle, degrees;
    unsigned long whole, minutes;

    longitude = *position;
    if (!(longitude.hi & 0x80000000))
        *text = g_eastLetter;
    else
        *text = g_westLetter;
    ImportTable.utilities.link->longitudeToBinaryAngle(&angle, position);
    // A turn spans 2^32 binary angle units. Fold the western half at 180 degrees.
    degrees = angle * (360.0 / 4294967296.0);
    if (degrees > 180.0)
        degrees = 360.0 - degrees;

    whole = (unsigned long)floor(degrees);
    minutes = (unsigned long)(g_minuteScale * ((degrees - whole) * 60.0) - ROUNDING_OFFSET);
    // Carry a rounded 60 minutes into the degrees field.
    if (minutes == (unsigned long)g_minuteScale * 60) {
        minutes -= (unsigned long)g_minuteScale * 60;
        ++whole;
    }
    sprintf(text + 1, minuteFormats[g_minuteDigits], whole, minutes / g_minuteScale);
}
