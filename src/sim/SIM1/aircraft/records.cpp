#include <math.h>
#include <fs6/fs6api.h>
#include "air_file.h"

extern double g_inchesToFeet, g_radiansPerDegree;
// GLOBAL: SIM1 0x2201d930
double g_pressureConversion = 70.7286096;

// AIR records are byte packed, including the 32-bit entries after a short.
#pragma pack(push, 1)
struct PositionRecord {
    AirPosition position;
    int value;
    unsigned short angle;
};
struct GeometryRecord {
    int reference, length, span;
    short dimensions[3];
    int area, offsets[2];
};
#pragma pack(pop)

// Original: SIM1.sim 0x2200f480
// FUNCTION: SIM1 0x2200f480
void ReadAirWord(AirFile*, void* dest, const void* source, unsigned)
{
    *(unsigned*)dest = *(const unsigned short*)source;
}

// Original: SIM1.sim 0x2200f4a0
// FUNCTION: SIM1 0x2200f4a0
void ReadAirFlag(AirFile* data, void*, const void*, unsigned)
{
    data->flag259 = 1;
}

// Original: SIM1.sim 0x2200f4b0
// FUNCTION: SIM1 0x2200f4b0
void ReadAirPosition(AirFile* data, void*, const void* source, unsigned)
{
    const PositionRecord* record = (const PositionRecord*)source;
    data->position = record->position;
    data->positionValue = record->value;
    data->positionAngle = (unsigned)record->angle << 16;
}

// Original: SIM1.sim 0x2200f4f0
// FUNCTION: SIM1 0x2200f4f0
void ReadTankCapacities(AirFile*, void* dest, const void* source, unsigned)
{
    FUEL_TANKS* tanks = (FUEL_TANKS*)dest;
    const unsigned* capacity = (const unsigned*)source;
    tanks->center.capacity = capacity[0];
    tanks->left_main.capacity = capacity[1];
    tanks->right_main.capacity = capacity[2];
    tanks->left_aux.capacity = capacity[3];
    tanks->right_aux.capacity = capacity[4];
    tanks->left_tip.capacity = capacity[5];
    tanks->right_tip.capacity = capacity[6];
    tanks->center2.capacity = capacity[7];
    tanks->center3.capacity = capacity[8];
    tanks->external1.capacity = capacity[9];
    tanks->external2.capacity = capacity[10];
}

// Original: SIM1.sim 0x2200f540
// FUNCTION: SIM1 0x2200f540
void ReadFixedWing(AirFile* data, void*, const void* source, unsigned size)
{
    void* fixedWing = data->fixedWing;
    if (data->category != 1 && data->category != 3)
        ((FS6API*)ImportTable.api.linkage)->memory_copy(fixedWing, (void*)source, size);
}

// Original: SIM1.sim 0x2200f570
// FUNCTION: SIM1 0x2200f570
void ReadAirEngine(AirFile* data, void*, const void* source, unsigned)
{
    data->hasEngine = 1;
    const AirEngine* record = (const AirEngine*)source;
    data->engine.displacement = record->displacement * pow(g_inchesToFeet, 3.0);
    data->engine.compression = record->compression;
    data->engine.cylinders = record->cylinders;
    data->engine.parameters[0] = record->parameters[0];
    data->engine.parameters[1] = record->parameters[1];
    data->engine.parameters[2] = record->parameters[2];
    data->engine.parameters[3] = record->parameters[3];
    data->engine.flags = record->flags;
    data->engine.pressure1 = record->pressure1 * g_pressureConversion;
    data->engine.pressure2 = record->pressure2 * g_pressureConversion;
    data->engine.limits[0] = record->limits[0];
    data->engine.limits[1] = record->limits[1];
    data->engine.limits[2] = record->limits[2];
    data->engine.options = record->options;
    data->engine.pressure3 = record->pressure3 * g_pressureConversion;
    data->engine.factor = record->factor;
}

// Original: SIM1.sim 0x2200f690
// FUNCTION: SIM1 0x2200f690
void ReadAirPropeller(AirFile* data, void*, const void* source, unsigned)
{
    data->hasPropeller = 1;
    const AirPropeller* record = (const AirPropeller*)source;
    data->propeller.type = record->type;
    data->propeller.diameter = record->diameter;
    data->propeller.inertia = record->inertia;
    data->propeller.maximumPitch = record->maximumPitch * g_radiansPerDegree;
    data->propeller.minimumPitch = record->minimumPitch * g_radiansPerDegree;
    data->propeller.parameters[0] = record->parameters[0];
    data->propeller.parameters[1] = record->parameters[1];
    data->propeller.parameters[2] = record->parameters[2];
    data->propeller.angle = record->angle * g_radiansPerDegree;
    data->propeller.factor = record->factor;
}

// Original: SIM1.sim 0x2200f750
// FUNCTION: SIM1 0x2200f750
void ReadAirGeometry(AirFile* data, void*, const void* source, unsigned)
{
    const GeometryRecord* record = (const GeometryRecord*)source;
    data->geometry.reference = record->reference;
    data->geometry.length = (short)record->length;
    data->geometry.span = (short)record->span;
    data->geometry.dimensions[0] = record->dimensions[0];
    data->geometry.dimensions[1] = record->dimensions[1];
    data->geometry.dimensions[2] = record->dimensions[2];
    data->geometry.area = record->area;
    data->geometry.offsets[0] = (short)record->offsets[0];
    data->geometry.offsets[1] = (short)record->offsets[1];
}

// Original: SIM1.sim 0x2200f7c0
// FUNCTION: SIM1 0x2200f7c0
void ReadAirRecord4613(AirFile* data, void*, const void* source, unsigned)
{
    const short* words = (const short*)source;
    data->values4613[0] = words[0];
    data->values4613[1] = words[2];
    data->values4613[2] = words[4];
    data->values4613[3] = words[6];
    data->values4613[4] = words[8];
}

// Original: SIM1.sim 0x2200f810
// FUNCTION: SIM1 0x2200f810
void ReadAirRecord4614(AirFile* data, void*, const void* source, unsigned)
{
    const short* words = (const short*)source;
    data->values4614[0] = words[0];
    data->values4614[1] = words[2];
    data->values4614[2] = words[4];
    data->values4614[3] = words[6];
}

// Original: SIM1.sim 0x22010ae0
// FUNCTION: SIM1 0x22010ae0
void ReadStation(AirStation* station, const void* source)
{
    const unsigned* fields = (const unsigned*)source;
    station->data[0] = fields[0];
    station->data[1] = fields[1];
    station->data[2] = fields[2];
    station->data[3] = fields[3];
    station->data[4] = fields[4];
    station->data[5] = fields[5];
    station->data[6] = fields[6];
    station->data[7] = fields[7];
    station->data[8] = fields[8];
    station->data[9] = fields[9];
    station->data[10] = fields[10];
    station->data[11] = fields[11];
    station->data[12] = fields[12];
    station->data[13] = fields[13];
}

// Original: SIM1.sim 0x2200f850
// FUNCTION: SIM1 0x2200f850
void ReadAirStations(AirFile* data, void*, const void* source, unsigned)
{
    const AirStationRecord* stations = (const AirStationRecord*)source;
    ReadStation(&data->stations[0], stations[0]);
    ReadStation(&data->stations[1], stations[1]);
    ReadStation(&data->stations[2], stations[2]);
    ReadStation(&data->stations[3], stations[3]);
    ReadStation(&data->stations[4], stations[4]);
    ReadStation(&data->stations[5], stations[5]);
    ReadStation(&data->stations[6], stations[6]);
    ReadStation(&data->stations[7], stations[7]);
    ReadStation(&data->stations[8], stations[8]);
    ReadStation(&data->stations[9], stations[9]);
    ReadStation(&data->stations[10], stations[10]);
    ReadStation(&data->stations[11], stations[11]);
    ReadStation(&data->stations[12], stations[12]);
    ReadStation(&data->stations[13], stations[13]);
    ReadStation(&data->stations[14], stations[14]);
}

// Original: SIM1.sim 0x2200f970
// FUNCTION: SIM1 0x2200f970
void ReadAirTurbine(AirFile* data, void*, const void* source, unsigned)
{
    const int* values = (const int*)source;
    data->turbine.parameters[0] = (short)values[0];
    data->turbine.parameters[1] = (short)values[1];
    data->turbine.parameters[2] = (short)values[2];
    data->turbine.parameters[3] = (short)values[3];
    data->turbine.parameters[4] = (short)values[4];
    data->turbine.parameters[5] = (short)values[5];
    data->turbine.parameters[6] = (short)values[6];
    data->turbine.parameters[7] = (short)values[7];
    data->turbine.parameters[8] = (short)values[8];
    data->turbine.parameters[9] = (short)values[9];
    data->turbine.parameters[10] = (short)values[10];
    data->turbine.reference = values[11];
    data->turbine.limits[0] = (short)values[12];
    data->turbine.limits[1] = (short)values[13];
    data->turbine.limits[2] = (short)values[14];
    data->turbine.limits[3] = (short)values[15];
    data->turbine.scales[0] = values[16];
    data->turbine.scales[1] = values[17];
    data->turbine.settings[0] = (short)values[18];
    data->turbine.settings[1] = (short)values[19];
    data->turbine.value = values[20];
}

// Original: SIM1.sim 0x2200ff20
// FUNCTION: SIM1 0x2200ff20
void ReadEnginePositions(AirFile* data, void*, const void* source, unsigned)
{
    const ContactOffset* inches = (const ContactOffset*)source;
    data->engineFeet[0].x = inches[0].x * g_inchesToFeet;
    data->engineFeet[0].y = inches[0].y * g_inchesToFeet;
    data->engineFeet[0].z = inches[0].z * g_inchesToFeet;
    data->engineFeet[1].x = inches[1].x * g_inchesToFeet;
    data->engineFeet[1].y = inches[1].y * g_inchesToFeet;
    data->engineFeet[1].z = inches[1].z * g_inchesToFeet;
    data->engineFeet[2].x = inches[2].x * g_inchesToFeet;
    data->engineFeet[2].y = inches[2].y * g_inchesToFeet;
    data->engineFeet[2].z = inches[2].z * g_inchesToFeet;
    data->engineFeet[3].x = inches[3].x * g_inchesToFeet;
    data->engineFeet[3].y = inches[3].y * g_inchesToFeet;
    data->engineFeet[3].z = inches[3].z * g_inchesToFeet;

    // The shared ENG positions are converted back from the stored doubles.
    data->enginePosition[0].x = (short)(data->engineFeet[0].x / g_inchesToFeet);
    data->enginePosition[0].y = (short)(data->engineFeet[0].y / g_inchesToFeet);
    data->enginePosition[0].z = (short)(data->engineFeet[0].z / g_inchesToFeet);
    data->enginePosition[1].x = (short)(data->engineFeet[1].x / g_inchesToFeet);
    data->enginePosition[1].y = (short)(data->engineFeet[1].y / g_inchesToFeet);
    data->enginePosition[1].z = (short)(data->engineFeet[1].z / g_inchesToFeet);
    data->enginePosition[2].x = (short)(data->engineFeet[2].x / g_inchesToFeet);
    data->enginePosition[2].y = (short)(data->engineFeet[2].y / g_inchesToFeet);
    data->enginePosition[2].z = (short)(data->engineFeet[2].z / g_inchesToFeet);
    data->enginePosition[3].x = (short)(data->engineFeet[3].x / g_inchesToFeet);
    data->enginePosition[3].y = (short)(data->engineFeet[3].y / g_inchesToFeet);
    data->enginePosition[3].z = (short)(data->engineFeet[3].z / g_inchesToFeet);
}
