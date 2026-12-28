#include <math.h>
#include "air_file.h"

extern double g_inchesToFeet, g_inverse256;

struct Suspension {
    int stiffness, damping;
    unsigned impactLimit;
};
struct WheelRecord {
    int flags[2];
    ContactOffset main, center;
    int parameters[6];
    Suspension mainSpring, centerSpring;
};
struct BodyPoint {
    ContactOffset inches;
    unsigned impactLimit;
};

// Original: SIM1.sim 0x22010970
// FUNCTION: SIM1 0x22010970
int InitializeContact(ContactPoint* point, int type)
{
    point->type = type;
    point->x = point->inches.x * g_inchesToFeet;
    point->y = point->inches.y * g_inchesToFeet;
    point->z = point->inches.z * g_inchesToFeet;
    point->enabled = (point->inches.x | point->inches.y | point->inches.z) != 0;
    return point->enabled;
}

// Original: SIM1.sim 0x2200fa60
// FUNCTION: SIM1 0x2200fa60
void ReadWheelContacts(AirFile* data, void*, const void* source, unsigned)
{
    const WheelRecord* record = (const WheelRecord*)source;
    data->gearFlags[0] = record->flags[0];
    data->gearFlags[1] = record->flags[1];
    int i;
    for (i = 0; i < 6; ++i)
        data->gearParameters[i] = record->parameters[i];

    ContactPoint* wheels = data->contacts;
    wheels[0].inches = record->center;
    wheels[2].inches = record->main;
    wheels[2].stiffness = record->mainSpring.stiffness;
    wheels[2].damping = record->mainSpring.damping;
    wheels[2].impactLimit = record->mainSpring.impactLimit;
    wheels[0].stiffness = record->centerSpring.stiffness;
    wheels[0].damping = record->centerSpring.damping;
    wheels[0].impactLimit = record->centerSpring.impactLimit;

    // A nonzero lateral offset describes a symmetric pair.
    for (i = 0; i < 2; ++i) {
        ContactPoint& original = wheels[i ? 0 : 2];
        ContactPoint& mirror = wheels[i ? 3 : 1];
        if (original.inches.x) {
            mirror.inches = original.inches;
            mirror.stiffness = original.stiffness;
            mirror.damping = original.damping;
            mirror.impactLimit = original.impactLimit;
            mirror.inches.x = -mirror.inches.x;
        } else {
            mirror.inches.x = mirror.inches.y = mirror.inches.z = 0;
        }
    }
    data->wheelCount = 0;
    for (i = 0; i < 4; ++i)
        data->wheelCount += InitializeContact(&wheels[i], 0);
    if (fabs(wheels[2].x) < 2.2835 && wheels[2].x != 0.0 && data->model == '3') {
        wheels[1].x = -2.2835;
        wheels[2].x = 2.2835;
    }
}

// Original: SIM1.sim 0x2200fca0
// FUNCTION: SIM1 0x2200fca0
void SetContactStiffness(ContactPoint* point, double load)
{
    double x = point->inches.x;
    double z = point->inches.z;
    double arm = sqrt((x * x + z * z) * g_inchesToFeet * g_inchesToFeet);
    if (arm == 0.0)
        point->stiffness = 0;
    else
        point->stiffness = (int)(load / arm);
    point->damping = point->stiffness / 4;
}

// Original: SIM1.sim 0x2200fd10
// FUNCTION: SIM1 0x2200fd10
void ReadBodyContacts(AirFile* data, void*, const void* source, unsigned)
{
    const BodyPoint* record = (const BodyPoint*)source;
    ContactPoint* points = &data->contacts[4];
    // The third source position supplies both sides of the aircraft.
    const int order[] = { 2, 2, 1, 0, 3, 4 };
    int i;
    for (i = 0; i < 6; ++i) {
        points[i].inches = record[order[i]].inches;
        points[i].impactLimit = record[order[i]].impactLimit;
    }
    points[0].inches.x = -points[0].inches.x;

    const FUEL_TANKS& tanks = data->tanks;
    unsigned capacity = tanks.center.capacity + tanks.left_main.capacity + tanks.left_aux.capacity +
        tanks.left_tip.capacity + tanks.right_main.capacity + tanks.right_aux.capacity +
        tanks.right_tip.capacity + tanks.center2.capacity + tanks.center3.capacity +
        tanks.external1.capacity + tanks.external2.capacity;
    double load = (capacity * (double)data->fuelDensity * g_inverse256 + data->emptyWeight) *
        (25.0 / 3.0);
    // The two passes visit the mirrored pair and the center points in
    // different orders (0x2200fe77 and 0x2200fed5).
    SetContactStiffness(&points[3], load);
    SetContactStiffness(&points[1], load);
    SetContactStiffness(&points[0], load);
    SetContactStiffness(&points[2], load);
    SetContactStiffness(&points[4], load);
    SetContactStiffness(&points[5], load);

    InitializeContact(&points[1], 1);
    InitializeContact(&points[0], 1);
    InitializeContact(&points[3], 1);
    InitializeContact(&points[2], 1);
    InitializeContact(&points[4], 1);
    InitializeContact(&points[5], 1);
}
