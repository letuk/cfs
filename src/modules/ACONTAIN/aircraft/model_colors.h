#ifndef ACONTAIN_MODEL_COLORS_H
#define ACONTAIN_MODEL_COLORS_H

#include <fs6/global.h>

// Reads the colors 00 to 15 of a model from the section [colors] of its model.cfg.
int LoadColors(AIRCRAFT_CONTAINER* aircraft); // 0x206030b0
unsigned short FindColor(char* name); // 0x20603160

#endif
