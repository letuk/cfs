#ifndef ADVDRV_AIRCRAFT_OPERATORS_H
#define ADVDRV_AIRCRAFT_OPERATORS_H

// Operators that replace the number of an aircraft of the mission by one of its values.
void AircraftLatitude(void); // 0x206187f0
void AircraftLongitude(void); // 0x20618850
void AircraftAltitude(void); // 0x206188c0
void AircraftPitch(void); // 0x20618940
void AircraftBank(void); // 0x206189b0
void AircraftHeading(void); // 0x20618a20
void AircraftGroundDistance(void); // 0x20618a80
void AircraftDistance(void); // 0x20618b00
void AircraftClosingSpeed(void); // 0x20618b80
void AircraftRelativeBearing(void); // 0x20618be0
void AircraftValue(void); // 0x20618c40
void AircraftFirstCount(void); // 0x20618ca0
void AircraftSecondCount(void); // 0x20618cf0

#endif
