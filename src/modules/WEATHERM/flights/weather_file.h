#ifndef WEATHERM_WEATHER_FILE_H
#define WEATHERM_WEATHER_FILE_H

#include "module/services.h"

void HandleNotification(unsigned notification, unsigned data);
void LoadWeather(const FlightFile* file);
void SaveWeather(const FlightFile* file);
void ConvertCloudCoverage(unsigned short* value, char* text, int parse);
void ConvertThunderCoverage(unsigned short* value, char* text, int parse);

#endif
