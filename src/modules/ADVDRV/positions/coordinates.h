#ifndef ADVDRV_COORDINATES_H
#define ADVDRV_COORDINATES_H

#include <fs6/global.h>

// Angles of the programs are in degrees. The program chooses the hemisphere
// that counts as positive, north and west by default.
void SetLatitude(double degrees, SIF48* latitude); // 0x206158c0
double GetLatitude(SIF48 latitude); // 0x20615980
void SetLongitude(double degrees, ANGL48* longitude); // 0x206159b0
double GetLongitude(ANGL48 longitude); // 0x206159e0
double LongitudeToDegrees(ANGL48 longitude); // 0x20615a10
void DegreesToLongitude(double degrees, ANGL48* longitude); // 0x20615a30
void SetFixed(double value, SIF48* fixed); // 0x20615aa0
double FixedToDouble(SIF48 fixed); // 0x20615b10

#endif
