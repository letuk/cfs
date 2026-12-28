#ifndef SIM1_SUPPLY_H
#define SIM1_SUPPLY_H

struct FuelFeed;
void InitializeTankMasks();
void ReadFuelLevels();
void ConsumeFuel(const FuelFeed* feed);
void WriteFuelLevels();
void UpdateFuel(int estimate);

#endif
