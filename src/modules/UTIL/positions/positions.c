#include <math.h>
#include "module/functions.h"

// Longitudes and latitudes consist of a 32-bit integer and a 16-bit fraction.
#define FRACTION_SCALE 65536.0

#define PI 3.14159265359
#define EARTH_RADIUS 6367390.12

// Distance between the equator and a pole
#define MAXIMUM_LATITUDE 10001750

// Shorter vectors have no direction.
#define MINIMUM_LENGTH 0.0001

typedef struct AngleFunctions {
    double sine;
    double cosine;
} AngleFunctions;

typedef struct RotationFunctions {
    AngleFunctions pitch;
    AngleFunctions bank;
    AngleFunctions heading;
} RotationFunctions;

static int IsPositionValid(const LATLONALT* position);

// GLOBAL: UTIL 0x20ab4dc8
static double g_randomFraction;

// Original: UTIL.DLL 0x20aa4c80
// FUNCTION: UTIL 0x20aa4c80
void DoubleToLongitude(const double* value, ANGL48* longitude)
{
    double number = *value;
    unsigned long whole = (unsigned long)number;

    longitude->hi = whole;
    longitude->lo = (unsigned short)((number - whole) * FRACTION_SCALE);
}

// Original: UTIL.DLL 0x20aa4cd0
// FUNCTION: UTIL 0x20aa4cd0
void LongitudeToDouble(double* value, const ANGL48* longitude)
{
    *value = longitude->hi + longitude->lo / FRACTION_SCALE;
}

// Original: UTIL.DLL 0x20aa4d10
// FUNCTION: UTIL 0x20aa4d10
void DoubleToLatitude(const double* meters, SIF48* latitude)
{
    double number = *meters;

    if (number < 0.0) {
        number = (281474976710656.0 - number * -65536.0) / FRACTION_SCALE;
    }
    latitude->i = (int)number;
    latitude->f = (unsigned short)((number - latitude->i) * FRACTION_SCALE);
}

// Original: UTIL.DLL 0x20aa4d70
// FUNCTION: UTIL 0x20aa4d70
void LatitudeToDouble(double* meters, const SIF48* latitude)
{
    double number = (unsigned long)latitude->i * FRACTION_SCALE + latitude->f;

    *meters = number;
    if (latitude->i < 0) {
        *meters = (281474976710656.0 - number) * -1.0;
    }
    *meters /= FRACTION_SCALE;
}

// Original: UTIL.DLL 0x20aa4de0
// FUNCTION: UTIL 0x20aa4de0
void InitializeRandomFraction(void)
{
    unsigned long time;

    do {
        time = ImportTable.api.link->application_time_get();
    } while (time == 0);
    g_randomFraction = 1.0 / time;
}

// Original: UTIL.DLL 0x20aa4e10
// FUNCTION: UTIL 0x20aa4e10
double RandomFraction(void)
{
    double whole;

    g_randomFraction = modf(g_randomFraction * 214013.0 + 2531011.0, &whole);
    return g_randomFraction;
}

// Original: UTIL.DLL 0x20aa4e50
// FUNCTION: UTIL 0x20aa4e50
void GetPositionOffset(const LATLONALT* position, const LATLONALT* origin, Vector* offset)
{
    LATLONALT difference;
    SIF48 east;
    double fraction;
    int positionValid = IsPositionValid(position);
    int originValid = IsPositionValid(origin);

    if (positionValid && originValid) {
        SubtractPositions(&difference, position, origin);
        LongitudeToMeters(&difference.lon, &origin->lat, &east);
        offset->x = (fraction = east.f / FRACTION_SCALE) + east.i;
        offset->y = (fraction = difference.alt.f / FRACTION_SCALE) + difference.alt.i;
        offset->z = (fraction = difference.lat.f / FRACTION_SCALE) + difference.lat.i;
    } else {
        ImportTable.api.link->memory_set(offset, 0, sizeof(*offset));
    }
}

// Original: UTIL.DLL 0x20aa4f30
// FUNCTION: UTIL 0x20aa4f30
void MovePosition(const Vector* offset, const LATLONALT* origin, LATLONALT* moved)
{
    LATLONALT difference;
    SIF48 east;
    double fraction;
    int valid = IsPositionValid(origin);

    if (!valid) {
        *moved = *origin;
        return;
    }
    difference.lat.i = (int)floor(offset->z);
    fraction = offset->z;
    fraction -= difference.lat.i;
    difference.lat.f = (unsigned short)(fraction * FRACTION_SCALE);
    difference.alt.i = (int)floor(offset->y);
    fraction = offset->y;
    fraction -= difference.alt.i;
    difference.alt.f = (unsigned short)(fraction * FRACTION_SCALE);
    difference.lon.hi = 0;
    difference.lon.lo = 0;
    AddPositions(moved, origin, &difference);

    // The longitude depends on the new latitude.
    difference.lat.i = 0;
    difference.lat.f = 0;
    difference.alt.i = 0;
    difference.alt.f = 0;
    east.i = (int)floor(offset->x);
    fraction = offset->x - east.i;
    east.f = (unsigned short)(fraction * FRACTION_SCALE);
    MetersToLongitude(&east, &moved->lat, &difference.lon);
    AddPositions(moved, moved, &difference);

    // Retail checks the origin again instead of the new position.
    valid = IsPositionValid(origin);
    if (!valid) {
        *moved = *origin;
    }
}

// Original: UTIL.DLL 0x20aa5060
// FUNCTION: UTIL 0x20aa5060
static int IsPositionValid(const LATLONALT* position)
{
    if (position->lat.i >= -MAXIMUM_LATITUDE && position->lat.i <= MAXIMUM_LATITUDE) {
        return 1;
    }
    return 0;
}

// Original: UTIL.DLL 0x20aa5090
// FUNCTION: UTIL 0x20aa5090
void BinaryToRadians(const BinaryRotation* binary, Rotation* rotation)
{
    rotation->pitch = (long)binary->pitch * (2.0 * PI / 4294967296.0);
    rotation->bank = (long)binary->bank * (2.0 * PI / 4294967296.0);
    rotation->heading = (long)binary->heading * (2.0 * PI / 4294967296.0);
}

// Original: UTIL.DLL 0x20aa50c0
// FUNCTION: UTIL 0x20aa50c0
void RadiansToBinary(const Rotation* rotation, BinaryRotation* binary)
{
    binary->pitch = (long)(rotation->pitch * (4294967296.0 / (2.0 * PI)));
    binary->bank = (long)(rotation->bank * (4294967296.0 / (2.0 * PI)));
    binary->heading = (long)(rotation->heading * (4294967296.0 / (2.0 * PI)));
}

// Original: UTIL.DLL 0x20aa5100
// FUNCTION: UTIL 0x20aa5100
static void GetRotationFunctions(const Rotation* rotation, RotationFunctions* functions)
{
    functions->pitch.sine = sin(rotation->pitch);
    functions->pitch.cosine = cos(rotation->pitch);
    functions->bank.sine = sin(rotation->bank);
    functions->bank.cosine = cos(rotation->bank);
    functions->heading.sine = sin(rotation->heading);
    functions->heading.cosine = cos(rotation->heading);
}

// Original: UTIL.DLL 0x20aa5140
// FUNCTION: UTIL 0x20aa5140
void BuildRotationMatrix(const Rotation* rotation, RotationMatrix* matrix)
{
    RotationFunctions f;

    GetRotationFunctions(rotation, &f);
    matrix->rows[0][0] = f.heading.cosine * f.bank.cosine + f.heading.sine * f.pitch.sine * f.bank.sine;
    matrix->rows[0][1] = f.heading.sine * f.pitch.sine * f.bank.cosine - f.heading.cosine * f.bank.sine;
    matrix->rows[0][2] = f.heading.sine * f.pitch.cosine;
    matrix->rows[1][0] = f.pitch.cosine * f.bank.sine;
    matrix->rows[1][1] = f.pitch.cosine * f.bank.cosine;
    matrix->rows[1][2] = -f.pitch.sine;
    matrix->rows[2][0] = f.heading.cosine * f.pitch.sine * f.bank.sine - f.heading.sine * f.bank.cosine;
    matrix->rows[2][1] = f.heading.sine * f.bank.sine + f.heading.cosine * f.pitch.sine * f.bank.cosine;
    matrix->rows[2][2] = f.heading.cosine * f.pitch.cosine;
}

// Original: UTIL.DLL 0x20aa5240
// FUNCTION: UTIL 0x20aa5240
void RotateByMatrix(const Vector* vector, const RotationMatrix* matrix, Vector* rotated)
{
    Vector result;

    result.x = matrix->rows[0][0] * vector->x + matrix->rows[0][1] * vector->y + matrix->rows[0][2] * vector->z;
    result.y = matrix->rows[1][0] * vector->x + matrix->rows[1][1] * vector->y + matrix->rows[1][2] * vector->z;
    result.z = matrix->rows[2][0] * vector->x + matrix->rows[2][1] * vector->y + matrix->rows[2][2] * vector->z;
    *rotated = result;
}

// The inverse of a rotation matrix is its transpose.
// Original: UTIL.DLL 0x20aa52d0
// FUNCTION: UTIL 0x20aa52d0
void RotateByInverse(const Vector* vector, const RotationMatrix* matrix, Vector* rotated)
{
    Vector result;

    result.x = matrix->rows[0][0] * vector->x + matrix->rows[1][0] * vector->y + matrix->rows[2][0] * vector->z;
    result.y = matrix->rows[0][1] * vector->x + matrix->rows[1][1] * vector->y + matrix->rows[2][1] * vector->z;
    result.z = matrix->rows[0][2] * vector->x + matrix->rows[1][2] * vector->y + matrix->rows[2][2] * vector->z;
    *rotated = result;
}

// Rotation that turns the z axis into the direction of the vector, without bank.
// Original: UTIL.DLL 0x20aa5360
// FUNCTION: UTIL 0x20aa5360
void GetVectorRotation(const Vector* vector, Rotation* rotation)
{
    double length;

    if (fabs(vector->z) >= MINIMUM_LENGTH) {
        if (vector->z > 0.0) {
            rotation->heading = atan(vector->x / vector->z);
        } else {
            rotation->heading = atan(vector->x / vector->z) + PI;
        }
    } else if (fabs(vector->x) < MINIMUM_LENGTH) {
        rotation->heading = 0.0;
    } else if (vector->x > 0.0) {
        rotation->heading = PI / 2.0;
    } else {
        rotation->heading = -PI / 2.0;
    }

    length = sqrt(vector->x * vector->x + vector->z * vector->z);
    if (fabs(length) >= MINIMUM_LENGTH) {
        rotation->pitch = -atan(vector->y / length);
    } else if (vector->y > 0.0) {
        rotation->pitch = -PI / 2.0;
    } else {
        rotation->pitch = PI / 2.0;
    }
    rotation->bank = 0.0;
}

// Original: UTIL.DLL 0x20aa5480
// FUNCTION: UTIL 0x20aa5480
void PositionToRadians(const LATLONALT* position, double* latitude, double* longitude)
{
    LatitudeToDouble(latitude, &position->lat);
    *latitude *= 1.0 / EARTH_RADIUS;
    // The longitude is converted like a signed latitude, so that western ones are negative.
    LatitudeToDouble(longitude, (const SIF48*)&position->lon);
    *longitude *= PI / 0x7fffffff;
}

// Bearing in radians and distance in nautical miles. Both results are optional. The formulas
// count longitudes to the west.
// Original: UTIL.DLL 0x20aa54c0
// FUNCTION: UTIL 0x20aa54c0
void GetGreatCircle(const LATLONALT* from, const LATLONALT* to, double* bearing, double* distance)
{
    double latitude1;
    double longitude1;
    double latitude2;
    double longitude2;
    double angle;

    LatitudeToDouble(&latitude1, &from->lat);
    latitude1 *= 1.0 / EARTH_RADIUS;
    LatitudeToDouble(&longitude1, (const SIF48*)&from->lon);
    longitude1 *= -PI / 0x7fffffff;
    LatitudeToDouble(&latitude2, &to->lat);
    latitude2 *= 1.0 / EARTH_RADIUS;
    LatitudeToDouble(&longitude2, (const SIF48*)&to->lon);
    longitude2 *= -PI / 0x7fffffff;

    angle = acos(sin(latitude1) * sin(latitude2) +
        cos(latitude1) * cos(latitude2) * cos(longitude2 - longitude1));
    if (distance != NULL) {
        double degrees = angle * (180.0 / PI);

        *distance = degrees * 60.0;
    }
    if (bearing != NULL) {
        if (angle < 0.00001) {
            LATLONALT start;
            LATLONALT end;
            Vector offset;
            double direction;

            ImportTable.api.link->memory_set(&start, 0, sizeof(start));
            start.lat = from->lat;
            start.lon = from->lon;
            ImportTable.api.link->memory_set(&end, 0, sizeof(end));
            end.lat = to->lat;
            end.lon = to->lon;
            GetPositionOffset(&end, &start, &offset);
            direction = atan2(offset.x, offset.z);
            if (direction < 0.0) {
                *bearing = direction + 2.0 * PI;
            } else {
                *bearing = direction;
            }
        } else {
            double cosine = (sin(latitude2) - sin(latitude1) * cos(angle)) / (sin(angle) * cos(latitude1));
            double direction;

            if (cosine > 1.0) {
                cosine = 1.0;
            } else if (cosine < -1.0) {
                cosine = -1.0;
            }
            direction = acos(cosine);
            if (sin(longitude2 - longitude1) > 0.0) {
                *bearing = 2.0 * PI - direction;
            } else {
                *bearing = direction;
            }
        }
    }
}

// Original: UTIL.DLL 0x20aa5760
// FUNCTION: UTIL 0x20aa5760
double GetDistance(const LATLONALT* position, const LATLONALT* origin)
{
    Vector offset;

    GetPositionOffset(position, origin, &offset);
    return sqrt(offset.x * offset.x + offset.y * offset.y + offset.z * offset.z);
}

// Unit vector towards the position. Equal positions give a vertical one.
// Original: UTIL.DLL 0x20aa57b0
// FUNCTION: UTIL 0x20aa57b0
void GetDirection(Vector* direction, double* distance, const LATLONALT* position, const LATLONALT* origin)
{
    Vector offset;

    *distance = GetDistance(position, origin);
    GetPositionOffset(position, origin, &offset);
    if (fabs(*distance) < MINIMUM_LENGTH) {
        direction->x = 0.0;
        direction->z = 0.0;
        if (offset.y >= 0.0) {
            direction->y = 1.0;
        } else {
            direction->y = -1.0;
        }
    } else {
        direction->x = offset.x / *distance;
        direction->y = offset.y / *distance;
        direction->z = offset.z / *distance;
    }
}
