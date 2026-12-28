#include <math.h>
#include "module/state.h"
#include "dynamics/units.h"
#include "dynamics/motion.h"
#include "dynamics/tables.h"
#include "contact.h"
#include "aircraft/parameters.h"

extern double g_gravity;
extern double g_leftBrake, g_rightBrake;

// GLOBAL: SIM1 0x22027870
double g_rollingFriction;
// GLOBAL: SIM1 0x22027880
double g_sideFriction;
// GLOBAL: SIM1 0x22027898
double g_brakeMultiplier;

struct Friction {
    double rolling, side, brake;
};

// Original: SIM1.sim 0x220091c0
// FUNCTION: SIM1 0x220091c0
void SelectSurfaceFriction(ContactPoint* point)
{
    Friction coefficients[3][17] = {
        {
            {0.05, 0.64, 0.7}, {0.08, 0.64, 0.5}, {0.7, 0, 0}, {0.09, 0.64, 0.4},
            {0.05, 0.64, 0.7}, {0.06, 0.64, 0.5}, {0.09, 0.64, 0.5}, {0.06, 0.64, 0.5},
            {0.06, 0.64, 0.5}, {0.08, 0.64, 0.5}, {0.08, 0.64, 0.5}, {0.05, 0.64, 0.5},
            {0.08, 0.64, 0.5}, {0.02, 0.3, 0.05}, {0.02, 0.2, 0.05}, {0.05, 0.64, 0.7},
            {0.09, 0.64, 0.5}
        }, {
            {0.7, 0.7, 0}, {0.8, 0.8, 0}, {0.4, 0.8, 0}, {0.8, 0.85, 0},
            {0.7, 0.7, 0}, {0.8, 0.8, 0}, {0.9, 0.85, 0}, {0.7, 0.8, 0},
            {0.7, 0.8, 0}, {0.8, 0.8, 0}, {0.8, 0.8, 0}, {0.7, 0.8, 0},
            {0.8, 0.8, 0}, {0.3, 0.5, 0}, {0.3, 0.5, 0}, {0.7, 0.7, 0},
            {0.9, 0.85, 0}
        }, {
            {0.7, 0.7, 0}, {0.8, 0.8, 0}, {0.4, 0.8, 0}, {0.8, 0.85, 0},
            {0.7, 0.7, 0}, {0.8, 0.8, 0}, {0.9, 0.85, 0}, {0.7, 0.8, 0},
            {0.7, 0.8, 0}, {0.8, 0.8, 0}, {0.8, 0.8, 0}, {0.7, 0.8, 0},
            {0.8, 0.8, 0}, {0.3, 0.5, 0}, {0.3, 0.5, 0}, {0.7, 0.7, 0},
            {0.9, 0.85, 0}
        }
    };
    int surface;
    switch (g_surfaceType) {
    case 1: surface = 1; break;
    case 2: surface = 2; break;
    case 3: surface = 3; break;
    case 4: surface = 4; break;
    case 5: surface = 5; break;
    case 6: surface = 6; break;
    case 7: surface = 7; break;
    case 8: surface = 13; break;
    case 9: surface = 14; break;
    case 10: surface = 15; break;
    case 11: surface = 16; break;
    case 12: surface = 8; break;
    case 13: surface = 9; break;
    case 14: surface = 10; break;
    case 15: surface = 11; break;
    case 16: surface = 12; break;
    default: surface = 0; break;
    }

    int group;
    if (point->type == 0 && (ImportTable.global->gear_type == 1 || ImportTable.global->gear_type == 0))
        group = 0;
    else if (point->type == 0 && ImportTable.global->gear_type == 2)
        group = 1;
    else if (point->type == 1)
        group = 2;
    else
        group = 0;

    g_rollingFriction = coefficients[group][surface].rolling;
    g_sideFriction = coefficients[group][surface].side;
    g_brakeMultiplier = coefficients[group][surface].brake;
}

// Original: SIM1.sim 0x22009fe0
// FUNCTION: SIM1 0x22009fe0
void ComputeSideFriction(ContactPoint* point)
{
    AircraftCurve<17> bySlip = {17, {
        {0, 0}, {10, 0.6}, {15, 0.32}, {20, 0.91}, {30, 1}, {35, 1},
        {40, 1}, {60, 1}, {90, 1}, {120, 1}, {140, 1}, {145, 1},
        {150, 1}, {160, 0.91}, {165, 0.32}, {170, 0.6}, {180, 0}
    }};
    double degrees = point->slipAngle * g_degreesPerRadian * g_radiansPerAngleUnit;
    double previous = point->sideForce;
    point->sideForce = LookupCurve((const Curve*)&bySlip, fabs(degrees)) *
                       g_sideFriction * point->groundY;
    if (degrees < 0)
        point->sideForce = -point->sideForce;

    // Retail takes the absolute value of the comparison, including reverse travel.
    if (fabs(point->forwardSpeed < 1.0)) {
        double limit = -(previous - point->normalForce * -2.0 / g_gravity *
                         point->lateralSpeed / g_stepSeconds);
        if (point->sideForce < 0)
            point->sideForce = max(point->sideForce, limit);
        else
            point->sideForce = min(point->sideForce, limit);
    }
}

// Original: SIM1.sim 0x2200a2e0
// FUNCTION: SIM1 0x2200a2e0
void ComputeRollingFriction(ContactPoint* point)
{
    AircraftCurve<4> bySpeed = {4, {{0, 2}, {6.76, 1.5}, {20.28, 1}, {999, 1}}};
    double rolling = LookupCurve((const Curve*)&bySpeed, fabs(point->forwardSpeed)) * g_rollingFriction;
    if (ImportTable.global->aircraft_toe_brakes_available) {
        if (point == &g_leftWheel)
            g_brakeFriction = g_brakeStrength * g_brakeMultiplier * g_leftBrake * g_inverse32767;
        if (point == &g_rightWheel)
            g_brakeFriction = g_brakeStrength * g_brakeMultiplier * g_rightBrake * g_inverse32767;
    }
    point->rollingForce = -(rolling + g_brakeFriction) * point->groundY;
    if (fabs(point->forwardSpeed < 1.0)) {
        double limit = -(point->normalForce / g_gravity * fabs(point->forwardSpeed) / g_stepSeconds);
        point->rollingForce = max(point->rollingForce, limit);
    }
    if (point->forwardSpeed < 0)
        point->rollingForce = -point->rollingForce;
}
