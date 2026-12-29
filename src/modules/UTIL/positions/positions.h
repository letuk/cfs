#ifndef UTIL_POSITIONS_H
#define UTIL_POSITIONS_H

#include "module/imports.h"

// Meters. x points east, y up and z north. A rotated vector refers to the axes of an object.
typedef struct Vector {
    double x;
    double y;
    double z;
} Vector;

// Radians. Positive pitch is nose down, the bank turns around z.
typedef struct Rotation {
    double pitch;
    double bank;
    double heading;
} Rotation;

typedef struct BinaryRotation {
    unsigned long pitch; // 32 bits for a full turn.
    unsigned long bank;
    unsigned long heading;
} BinaryRotation;

typedef struct RotationMatrix {
    double rows[3][3];
} RotationMatrix;

void InitializeRandomFraction(void); // 0x20aa4de0
double RandomFraction(void); // 0x20aa4e10

void DoubleToLongitude(const double* value, ANGL48* longitude); // 0x20aa4c80
void LongitudeToDouble(double* value, const ANGL48* longitude); // 0x20aa4cd0
void DoubleToLatitude(const double* meters, SIF48* latitude); // 0x20aa4d10
void LatitudeToDouble(double* meters, const SIF48* latitude); // 0x20aa4d70

void GetPositionOffset(const LATLONALT* position, const LATLONALT* origin, Vector* offset); // 0x20aa4e50
void MovePosition(const Vector* offset, const LATLONALT* origin, LATLONALT* moved); // 0x20aa4f30
void BinaryToRadians(const BinaryRotation* binary, Rotation* rotation); // 0x20aa5090
void RadiansToBinary(const Rotation* rotation, BinaryRotation* binary); // 0x20aa50c0
void BuildRotationMatrix(const Rotation* rotation, RotationMatrix* matrix); // 0x20aa5140
void RotateByMatrix(const Vector* vector, const RotationMatrix* matrix, Vector* rotated); // 0x20aa5240
void RotateByInverse(const Vector* vector, const RotationMatrix* matrix, Vector* rotated); // 0x20aa52d0
void GetVectorRotation(const Vector* vector, Rotation* rotation); // 0x20aa5360
void PositionToRadians(const LATLONALT* position, double* latitude, double* longitude); // 0x20aa5480
void GetGreatCircle(const LATLONALT* from, const LATLONALT* to, double* bearing, double* distance); // 0x20aa54c0
double GetDistance(const LATLONALT* position, const LATLONALT* origin); // 0x20aa5760
void GetDirection(Vector* direction, double* distance, const LATLONALT* position, const LATLONALT* origin); // 0x20aa57b0

#endif
