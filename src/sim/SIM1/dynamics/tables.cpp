#include "tables.h"

// Original: SIM1.sim 0x22015130
// FUNCTION: SIM1 0x22015130
double LookupCurve(const Curve* curve, double x)
{
    unsigned low = 0;
    unsigned high = curve->count - 1;
    unsigned middle = high / 2;

    // The caller supplies at least one point. Both endpoint checks precede
    // the loop's count test in the original.
    if (x <= curve->points[0].x)
        return curve->points[0].y;
    if (x > curve->points[high].x)
        return curve->points[high].y;

    if (!curve->count)
        return x;
    for (;;) {
        if (middle == low || middle == high) {
            low = middle;
            high = middle + 1;
            double fraction = (x - curve->points[low].x) /
                (curve->points[high].x - curve->points[low].x);
            double base = curve->points[low].y;
            return base + fraction * (curve->points[high].y - base);
        }
        if (x > curve->points[middle].x) {
            low = middle;
            middle = (middle + high) / 2;
        } else if (x < curve->points[middle].x) {
            high = middle;
            middle = (middle + low) / 2;
        } else
            return curve->points[middle].y;
    }
}

// Original: SIM1.sim 0x22015220
// FUNCTION: SIM1 0x22015220
double LookupGrid(const Grid* grid, double x, double y)
{
    const unsigned stride = grid->columns;
    const double* data = grid->values;
    unsigned row = 1, col = 1;
    unsigned top, bottom, left, right;
    double fy, fx;

    // Both dimensions include the header and at least two samples.
    if (y <= data[stride]) {
        top = 1;
        bottom = 2;
        fy = 0.0;
    } else if (y > data[(grid->rows - 1) * stride]) {
        bottom = grid->rows - 1;
        top = bottom - 1;
        fy = 1.0;
    } else {
        for (;;) {
            if (y > data[row * stride])
                ++row;
            else if (y == data[row * stride]) {
                top = row;
                bottom = row + 1;
                fy = 0.0;
                break;
            } else if (y < data[row * stride]) {
                top = row - 1;
                bottom = row;
                fy = (y - data[top * stride]) /
                    (data[bottom * stride] - data[top * stride]);
                break;
            }
        }
    }

    if (x <= data[1]) {
        left = 1;
        right = 2;
        fx = 0.0;
    } else if (x > data[stride - 1]) {
        right = stride - 1;
        left = right - 1;
        fx = 1.0;
    } else {
        for (;;) {
            if (x > data[col])
                ++col;
            else if (x == data[col]) {
                left = col;
                right = col + 1;
                fx = 0.0;
                break;
            } else if (x < data[col]) {
                left = col - 1;
                right = col;
                fx = (x - data[left]) / (data[right] - data[left]);
                break;
            }
        }
    }

    double a = data[top * stride + left];
    double b = data[top * stride + right];
    a += fy * (data[bottom * stride + left] - a);
    b += fy * (data[bottom * stride + right] - b);
    return a + fx * (b - a);
}

// Retail passes the fraction in AX, the base in CX and the signed delta in DX.
// Original: SIM1.sim 0x2200f110
// FUNCTION: SIM1 0x2200f110
short InterpolateFixed(short base, short delta, short fraction)
{
    return short(base + ((fraction * delta) >> 15));
}

// The two register-based lookups take an unsigned coordinate in AX and
// the table address in ESI. Differences wrap before signed interpolation.
// Original: SIM1.sim 0x2200f120
// FUNCTION: SIM1 0x2200f120
short LookupFixed32(const short* samples, unsigned short value)
{
    unsigned index = value >> 11;
    short delta = short(samples[index + 1] - samples[index]);
    return InterpolateFixed(samples[index], delta, (value & 0x7ff) << 4);
}

// Original: SIM1.sim 0x2200f148
// FUNCTION: SIM1 0x2200f148
short LookupFixed16(const short* samples, unsigned short value)
{
    unsigned index = value >> 12;
    short delta = short(samples[index + 1] - samples[index]);
    return InterpolateFixed(samples[index], delta, (value & 0xfff) << 3);
}

// GLOBAL: SIM1 0x2201d948
double g_upperIntegerLimit = 2147483647.0;
// GLOBAL: SIM1 0x2201d950
double g_lowerIntegerLimit = -2147483647.0;

// The original accepts its argument in ST(0). No direct caller is known.
// Original: SIM1.sim 0x2200f21f
// FUNCTION: SIM1 0x2200f21f
double LimitIntegerRange(double value)
{
    if (value >= g_upperIntegerLimit)
        value = g_upperIntegerLimit;
    if (!(value > g_lowerIntegerLimit))
        value = g_lowerIntegerLimit;
    return value;
}
