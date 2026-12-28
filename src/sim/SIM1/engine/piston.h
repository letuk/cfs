#ifndef SIM1_PISTON_H
#define SIM1_PISTON_H

#include "runtime.h"

void ReadEngineControls(const ENG* shared, RuntimeEngine* engine);
void SetStartingMixture(RuntimeEngine* engine);
void UpdateStarter(RuntimeEngine* engine);
void ComputePistonPower(RuntimeEngine* engine);
void UpdateExhaustTemperature(RuntimeEngine* engine);
void UpdateHeadTemperature(RuntimeEngine* engine);
void UpdateOilTemperature(RuntimeEngine* engine);
void UpdateOilPressure(RuntimeEngine* engine);
void UpdateFuelPressure(RuntimeEngine* engine);
void UpdateCoolantTemperature(RuntimeEngine* engine);
void UpdatePowerFraction(RuntimeEngine* engine);
void PublishEngineInstruments(ENG* shared, const RuntimeEngine* engine);
void UpdatePistonEngines();

#endif
