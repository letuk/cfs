#ifndef SIM1_TABLES_H
#define SIM1_TABLES_H

// Variable-length records in the simulator's packed table format.
// The count is immediately followed by doubles, even at offset four.
#pragma pack(push, 4)
struct CurvePoint {
    double x, y;
};

struct Curve {
    unsigned count;
    CurvePoint points[1];
};

struct Grid {
    unsigned rows, columns;
    double values[1];  // Row zero holds X coordinates, column zero holds Y.
};
#pragma pack(pop)

// The original uses count-prefixed tables in fixed aircraft data blocks.
// Storage bounds are inferred from the next observed fields, not file limits.
#pragma pack(push, 4)
template<int N> struct AircraftCurve {
    unsigned count;
    CurvePoint points[N];
};
#pragma pack(pop)

// Both aircraft grids are followed by unrelated fields. Capacities are
// upper bounds from their storage, including the row and column headers.
template<int N> struct PropellerGrid {
    unsigned rows, columns;
    double values[N];
};

short InterpolateFixed(short base, short delta, short fraction);
short LookupFixed16(const short* samples, unsigned short value);
short LookupFixed32(const short* samples, unsigned short value);
double LookupCurve(const Curve* curve, double x);
double LookupGrid(const Grid* grid, double x, double y);

#endif
