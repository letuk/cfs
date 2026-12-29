#include "module/functions.h"

// Private profile that replaces values of the flight that is loaded. Retail places these two
// variables behind the strings of flight_titles.c, so they come from an object of their own.

// GLOBAL: FLIGHT 0x2075d868
char g_overridePath[] = "FlightOverride";

// GLOBAL: FLIGHT 0x2075d878
FILETYPE g_overrideType = TYPE_FLIGHT;
