#ifndef SIM1_AIRDATA_H
#define SIM1_AIRDATA_H

#include "module/services.h"

extern double g_airForward, g_airLateral, g_airVertical, g_airSpeed;
extern double g_mach, g_temperatureRatio, g_pressureRatio;
extern double g_totalTemperatureRatio, g_totalPressureRatio;
extern double g_ambientFahrenheit;
void UpdateRamRatios();
double TrueToIndicated(double knots);
double IndicatedToTrue(double knots);
double UpdatePitot(double knots);
void UpdateAirData();

#endif
