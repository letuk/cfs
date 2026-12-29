#include <math.h>
#include <stdio.h> // Not used. The number of declarations affects the order of additions in retail.
#include <fs6/navigation.h>
#include "variables/variable_access.h"
#include "adventure/program.h"
#include "debug/console.h"
#include "module/events.h"
#include "module/imports.h"
#include "positions/coordinates.h"
#include "sound/sound.h"
#include "variables/variables.h"

#define DEGREES_PER_SHORT (360.0 / 65536.0)
#define DEGREES_PER_UNIT (360.0 / 4294967296.0)
#define DEGREES_PER_RADIAN 57.295779513
#define FEET_PER_METER 3.28084
#define FEET_TO_AUTOPILOT 19975.372799936114 // Meters with 16 fractional bits

#define NO_ALTITUDE (-9999)

// Bits of vor1_back_course_flags and vor2_back_course_flags
#define VOR_RECEIVED 0x80

// Bits of VOR_INFO_STRUCTURE::code
#define STATION_DME 0x01
#define STATION_GLIDE_SLOPE 0x40
#define STATION_LOCALIZER 0x80

#define INSTRUMENT_MISSING 2

#define OTHER_FIELD(offset, type) (*(type*)((char*)ImportTable.global.state + (offset)))
#define FIELD(type) OTHER_FIELD(variable->offset, type)

#define RECEIVER(variable) (*(VOR_INFO_STRUCTURE**)((char*)ImportTable.global.state->vor_info_ptr + (variable)->offset))
#define ADF_STATION ((VOR_INFO_STRUCTURE*)ImportTable.global.state->vor_info_ptr->adf_offset)

unsigned short ToDecimalDigits(unsigned number);

// Accessors of the simulator state. FIELD is the member of GLOBAL that the variable names.
// Original: ADVDRV.DLL 0x20613ea0
// FUNCTION: ADVDRV 0x20613ea0
double GetByte(const Variable* variable)
{
    return FIELD(unsigned char);
}

// Original: ADVDRV.DLL 0x20613ec0
// FUNCTION: ADVDRV 0x20613ec0
double GetShort(const Variable* variable)
{
    return FIELD(unsigned short);
}

// Original: ADVDRV.DLL 0x20613ee0
// FUNCTION: ADVDRV 0x20613ee0
double GetInteger(const Variable* variable)
{
    return FIELD(unsigned);
}

// Original: ADVDRV.DLL 0x20613f10
// FUNCTION: ADVDRV 0x20613f10
double GetByteFlag(const Variable* variable)
{
    return FIELD(char) != 0;
}

// Original: ADVDRV.DLL 0x20613f30
// FUNCTION: ADVDRV 0x20613f30
double GetShortFlag(const Variable* variable)
{
    return FIELD(short) != 0;
}

// Original: ADVDRV.DLL 0x20613f50
// FUNCTION: ADVDRV 0x20613f50
double GetInvertedShortFlag(const Variable* variable)
{
    return FIELD(short) == 0;
}

// Original: ADVDRV.DLL 0x20613f70
// FUNCTION: ADVDRV 0x20613f70
double GetIntegerFlag(const Variable* variable)
{
    return FIELD(int) != 0;
}

// Original: ADVDRV.DLL 0x20613f90
// FUNCTION: ADVDRV 0x20613f90
double GetShortFraction(const Variable* variable)
{
    return FIELD(unsigned short) / 65536.0;
}

// The next three divide by the value at full deflection.
// Original: ADVDRV.DLL 0x20613fc0
// FUNCTION: ADVDRV 0x20613fc0
double GetByteRatio(const Variable* variable)
{
    double limit = variable->first;

    return FIELD(signed char) / limit;
}

// Original: ADVDRV.DLL 0x20613ff0
// FUNCTION: ADVDRV 0x20613ff0
double GetShortRatio(const Variable* variable)
{
    double limit = variable->first;

    return FIELD(short) / limit;
}

// Original: ADVDRV.DLL 0x20614020
// FUNCTION: ADVDRV 0x20614020
double GetIntegerRatio(const Variable* variable)
{
    double limit = variable->first;
    double position = FIELD(unsigned);

    return position / limit;
}

// Original: ADVDRV.DLL 0x20614050
// FUNCTION: ADVDRV 0x20614050
double GetByteBits(const Variable* variable)
{
    return (FIELD(unsigned char) & (unsigned char)variable->first) != 0;
}

// Original: ADVDRV.DLL 0x20614080
// FUNCTION: ADVDRV 0x20614080
double GetShortBits(const Variable* variable)
{
    return (FIELD(unsigned short) & variable->first) != 0;
}

// Original: ADVDRV.DLL 0x206140b0
// FUNCTION: ADVDRV 0x206140b0
double GetPositionLatitude(const Variable* variable)
{
    return GetLatitude(FIELD(SIF48));
}

// Original: ADVDRV.DLL 0x206140d0
// FUNCTION: ADVDRV 0x206140d0
double GetPositionLongitude(const Variable* variable)
{
    return GetLongitude(FIELD(ANGL48));
}

// The comparison is always false: the altitude is unsigned and the constant negative.
// Original: ADVDRV.DLL 0x206140f0
// FUNCTION: ADVDRV 0x206140f0
double GetWeatherAltitude(const Variable* variable)
{
    unsigned short meters = FIELD(unsigned short);

    if (meters == NO_ALTITUDE)
        return 0.0;
    return meters * FEET_PER_METER;
}

// Feet from meters with 8 fractional bits
// Original: ADVDRV.DLL 0x20614130
// FUNCTION: ADVDRV 0x20614130
double GetGroundAltitude(const Variable* variable)
{
    return FIELD(unsigned) * 0.01281578;
}

// Original: ADVDRV.DLL 0x20614160
// FUNCTION: ADVDRV 0x20614160
double GetAltitude(const Variable* variable)
{
    return FixedToDouble(FIELD(SIF48)) * FEET_PER_METER;
}

// Feet from meters with 16 fractional bits
// Original: ADVDRV.DLL 0x20614190
// FUNCTION: ADVDRV 0x20614190
double GetAutopilotAltitude(const Variable* variable)
{
    return FIELD(unsigned) * 5.0061643906e-05;
}

// Original: ADVDRV.DLL 0x206141c0
// FUNCTION: ADVDRV 0x206141c0
double GetBank(const Variable* variable)
{
    return FIELD(int) * DEGREES_PER_UNIT;
}

// Original: ADVDRV.DLL 0x206141e0
// FUNCTION: ADVDRV 0x206141e0
double GetPitch(const Variable* variable)
{
    return FIELD(int) * -DEGREES_PER_UNIT;
}

// Original: ADVDRV.DLL 0x20614200
// FUNCTION: ADVDRV 0x20614200
double GetMagneticHeading(const Variable* variable)
{
    return (FIELD(unsigned) - (ImportTable.global.state->magvar << 16)) * DEGREES_PER_UNIT;
}

// Original: ADVDRV.DLL 0x20614240
// FUNCTION: ADVDRV 0x20614240
double GetMagneticDirection(const Variable* variable)
{
    return (unsigned short)(FIELD(unsigned short) - ImportTable.global.state->magvar) * DEGREES_PER_SHORT;
}

// Original: ADVDRV.DLL 0x20614270
// FUNCTION: ADVDRV 0x20614270
double GetSignedAngle(const Variable* variable)
{
    return FIELD(short) * DEGREES_PER_SHORT;
}

// Original: ADVDRV.DLL 0x206142a0
// FUNCTION: ADVDRV 0x206142a0
double GetAngle(const Variable* variable)
{
    return FIELD(unsigned short) * DEGREES_PER_SHORT;
}

// Original: ADVDRV.DLL 0x206142d0
// FUNCTION: ADVDRV 0x206142d0
double GetAngleOfAttack(const Variable* variable)
{
    short angle;

    ((SimulationLinkage*)ImportTable.global.state->sim_module_ptr)->getAlphaUnits(&angle);
    return angle * DEGREES_PER_SHORT;
}

// Megahertz from four decimal digits. The channels between end with 25 or 75 kHz.
// Original: ADVDRV.DLL 0x20614300
// FUNCTION: ADVDRV 0x20614300
double GetRadioFrequency(const Variable* variable)
{
    unsigned code = FIELD(unsigned short);
    double quarter = (code & 15) == 2 || (code & 15) == 7 ? 0.005 : 0.0;

    return quarter + ((code >> 12) & 15) * 10.0 + ((code >> 8) & 15) + ((code >> 4) & 15) * 0.1 +
        (code & 15) * 0.01 + 100.0;
}

// Kilohertz. The extended receiver has a digit for thousands and one for tenths.
// Original: ADVDRV.DLL 0x206143b0
// FUNCTION: ADVDRV 0x206143b0
double GetAdfFrequency(const Variable* variable)
{
    unsigned code;
    double frequency;

    frequency = ImportTable.global.state->adf_500_hz ? ((ImportTable.global.state->adf_ext_freq >> 8) & 15) * 1000.0 : 0.0;
    code = ImportTable.global.state->adf_freq;
    frequency += ((code >> 8) & 15) * 100.0 + ((code >> 4) & 15) * 10.0 + (code & 15);
    if (ImportTable.global.state->adf_500_hz)
        frequency += (ImportTable.global.state->adf_ext_freq & 15) * 0.1;
    return frequency;
}

// Inches of mercury from sixteenths of a millibar
// Original: ADVDRV.DLL 0x20614470
// FUNCTION: ADVDRV 0x20614470
double GetPressure(const Variable* variable)
{
    return FIELD(unsigned short) * 0.001845637584;
}

// Original: ADVDRV.DLL 0x206144a0
// FUNCTION: ADVDRV 0x206144a0
double GetTemperature(const Variable* variable)
{
    short temperature = FIELD(short);

    if (temperature == NO_ALTITUDE)
        temperature = 0;
    return temperature / 256.0;
}

// Gallons
// Original: ADVDRV.DLL 0x206144d0
// FUNCTION: ADVDRV 0x206144d0
double GetFuel(const Variable* variable)
{
    const TANK* tank = &FIELD(TANK);

    return tank->capacity * (tank->level / 8388607.0);
}

// Variables of the tuned stations. The offset selects one of the receivers.
// Original: ADVDRV.DLL 0x20614510
// FUNCTION: ADVDRV 0x20614510
double GetVorLatitude(const Variable* variable)
{
    if (!(OTHER_FIELD(variable->first, unsigned char) & VOR_RECEIVED))
        return 0.0;
    return GetLatitude(RECEIVER(variable)->lla.lat);
}

// Original: ADVDRV.DLL 0x20614550
// FUNCTION: ADVDRV 0x20614550
double GetVorLongitude(const Variable* variable)
{
    if (!(OTHER_FIELD(variable->first, unsigned char) & VOR_RECEIVED))
        return 0.0;
    return GetLongitude(RECEIVER(variable)->lla.lon);
}

// Original: ADVDRV.DLL 0x20614590
// FUNCTION: ADVDRV 0x20614590
double GetVorAltitude(const Variable* variable)
{
    if (!(OTHER_FIELD(variable->first, unsigned char) & VOR_RECEIVED))
        return 0.0;
    return FixedToDouble(RECEIVER(variable)->lla.alt) * FEET_PER_METER;
}

// Original: ADVDRV.DLL 0x206145d0
// FUNCTION: ADVDRV 0x206145d0
double GetVorBearing(const Variable* variable)
{
    const VOR_INFO_STRUCTURE* station;
    unsigned short bearing;
    int distance;

    if (!(OTHER_FIELD(variable->first, unsigned char) & VOR_RECEIVED))
        return 0.0;
    station = RECEIVER(variable);
    ImportTable.main.link->computeBearing(&station->lla, &ImportTable.global.state->plane0time.lla, &bearing, &distance);
    bearing += station->magvar;
    return bearing * DEGREES_PER_SHORT;
}

// Original: ADVDRV.DLL 0x20614640
// FUNCTION: ADVDRV 0x20614640
double GetLocalizerDirection(const Variable* variable)
{
    const VOR_INFO_STRUCTURE* station = RECEIVER(variable);

    if (!(station->code & STATION_LOCALIZER))
        return 0.0;
    return (unsigned short)(station->localizer_direction - station->magvar) * DEGREES_PER_SHORT;
}

// Original: ADVDRV.DLL 0x20614690
// FUNCTION: ADVDRV 0x20614690
double GetGlideSlope(const Variable* variable)
{
    const VOR_INFO_STRUCTURE* station = RECEIVER(variable);
    double slope;

    if (!(station->code & STATION_GLIDE_SLOPE))
        return 0.0;
    slope = station->ils_gs_slope;
    slope /= 131072.0;
    return asin(slope) * DEGREES_PER_RADIAN;
}

// Original: ADVDRV.DLL 0x206146f0
// FUNCTION: ADVDRV 0x206146f0
double GetObi(const Variable* variable)
{
    unsigned short direction = FIELD(unsigned short);

    if (!direction)
        direction = 360;
    return direction;
}

// Original: ADVDRV.DLL 0x20614720
// FUNCTION: ADVDRV 0x20614720
double GetStationBits(const Variable* variable)
{
    return (RECEIVER(variable)->code & (unsigned char)variable->first) != 0;
}

// Nautical miles
// Original: ADVDRV.DLL 0x20614750
// FUNCTION: ADVDRV 0x20614750
double GetDmeDistance(const Variable* variable)
{
    unsigned distance;

    if ((RECEIVER(variable)->code & STATION_DME) &&
        !ImportTable.main.link->getDmeReading(variable->first == 1 ? 1 : 3, &distance))
        return distance * 0.1;
    return 0.0;
}

// Original: ADVDRV.DLL 0x206147c0
// FUNCTION: ADVDRV 0x206147c0
double IsAdfReceived(const Variable* variable)
{
    return ADF_STATION->signal_strength != 0;
}

// Original: ADVDRV.DLL 0x206147f0
// FUNCTION: ADVDRV 0x206147f0
double GetAdfLatitude(const Variable* variable)
{
    if (!ADF_STATION->signal_strength)
        return 0.0;
    return GetLatitude(ADF_STATION->lla.lat);
}

// Original: ADVDRV.DLL 0x20614820
// FUNCTION: ADVDRV 0x20614820
double GetAdfLongitude(const Variable* variable)
{
    if (!ADF_STATION->signal_strength)
        return 0.0;
    return GetLongitude(ADF_STATION->lla.lon);
}

// Original: ADVDRV.DLL 0x20614850
// FUNCTION: ADVDRV 0x20614850
double GetAdfAltitude(const Variable* variable)
{
    if (!ADF_STATION->signal_strength)
        return 0.0;
    return FixedToDouble(ADF_STATION->lla.alt) * FEET_PER_METER;
}

// Original: ADVDRV.DLL 0x20614890
// FUNCTION: ADVDRV 0x20614890
double GetAdfBearing(const Variable* variable)
{
    unsigned bearing = ImportTable.global.state->adf_needle << 16;

    bearing -= ImportTable.global.state->magvar << 16;
    bearing += ImportTable.global.state->plane0time.heading;
    return bearing * DEGREES_PER_UNIT;
}

// Variables of the interpreter itself. Their offset is an address.
// Original: ADVDRV.DLL 0x206148e0
// FUNCTION: ADVDRV 0x206148e0
double GetProgramValue(const Variable* variable)
{
    return *(int*)variable->offset;
}

// Original: ADVDRV.DLL 0x206148f0
// FUNCTION: ADVDRV 0x206148f0
void SetProgramFlag(const Variable* variable, double value)
{
    *(int*)variable->offset = value != 0.0;
}

// Original: ADVDRV.DLL 0x20614920
// FUNCTION: ADVDRV 0x20614920
double GetRandom(const Variable* variable)
{
    return ImportTable.utility.link->randomFraction();
}

// Seconds since the start of the program
// Original: ADVDRV.DLL 0x20614930
// FUNCTION: ADVDRV 0x20614930
double GetElapsedTime(const Variable* variable)
{
    return (ImportTable.api.link->application_time_get() - g_startTime) * 0.001;
}

// Feet per minute from 1/256 meters per second
// Original: ADVDRV.DLL 0x20614960
// FUNCTION: ADVDRV 0x20614960
double GetVerticalSpeed(const Variable* variable)
{
    return FIELD(int) * 0.768946875;
}

// Original: ADVDRV.DLL 0x20614980
// FUNCTION: ADVDRV 0x20614980
double IsInstrumentWorking(const Variable* variable)
{
    return FIELD(char) == 1;
}

// Original: ADVDRV.DLL 0x206149b0
// FUNCTION: ADVDRV 0x206149b0
double GetTransponderCode(const Variable* variable)
{
    unsigned code = FIELD(unsigned short);

    return (code & 15) + ((code >> 12) & 15) * 1000.0 + ((code >> 4) & 15) * 10.0 + ((code >> 8) & 15) * 100.0;
}

// Magnetic direction of the movement during the last seconds, or the heading if the
// aircraft stands.
// Original: ADVDRV.DLL 0x20614a40
// FUNCTION: ADVDRV 0x20614a40
double GetGroundTrack(const Variable* variable)
{
    ANGL48 longitude;
    SIF48 eastOffset;
    SIF48 northOffset;
    double east;
    double north;
    double track;

    if (g_oldPosition->latitude.f == ImportTable.global.state->plane0time.lat.f &&
        g_oldPosition->latitude.i == ImportTable.global.state->plane0time.lat.i &&
        g_oldPosition->longitude.lo == ImportTable.global.state->plane0time.lon.lo &&
        g_oldPosition->longitude.hi == ImportTable.global.state->plane0time.lon.hi)
        return (ImportTable.global.state->plane0time.heading - (ImportTable.global.state->magvar << 16)) * DEGREES_PER_UNIT;
    longitude.lo = ImportTable.global.state->plane0time.lon.lo;
    longitude.hi = ImportTable.global.state->plane0time.lon.hi;
    if (longitude.lo < g_oldPosition->longitude.lo)
        --longitude.hi;
    longitude.lo -= g_oldPosition->longitude.lo;
    longitude.hi -= g_oldPosition->longitude.hi;
    ImportTable.utility.link->longitudeToMeters(&longitude, &ImportTable.global.state->plane0time.lat, &eastOffset);
    east = FixedToDouble(eastOffset);
    northOffset.f = ImportTable.global.state->plane0time.lat.f;
    northOffset.i = ImportTable.global.state->plane0time.lat.i;
    if (northOffset.f < g_oldPosition->latitude.f)
        --northOffset.i;
    northOffset.f -= g_oldPosition->latitude.f;
    northOffset.i -= g_oldPosition->latitude.i;
    north = FixedToDouble(northOffset);
    track = atan2(east, north) * DEGREES_PER_RADIAN;
    if (track < 0.0)
        track += 360.0;
    track -= ImportTable.global.state->magvar * DEGREES_PER_SHORT;
    if (track < 0.0)
        track += 360.0;
    return track;
}

// Negative for reverse thrust
// Original: ADVDRV.DLL 0x20614bb0
// FUNCTION: ADVDRV 0x20614bb0
double GetThrottle(const Variable* variable)
{
    short position = FIELD(short);

    if (position >= 0)
        return position / 16383.0;
    return position / (double)-ImportTable.global.state->throttle_lower_limit;
}

// Original: ADVDRV.DLL 0x20614c00
// FUNCTION: ADVDRV 0x20614c00
double GetSoundPlaying(const Variable* variable)
{
    return IsSoundPlaying();
}

// The next three accept numbers from first to second.
// Original: ADVDRV.DLL 0x20614c20
// FUNCTION: ADVDRV 0x20614c20
void SetByte(const Variable* variable, double value)
{
    unsigned number = (int)value;

    if (number >= (unsigned)variable->first && number <= (unsigned)variable->second)
        FIELD(unsigned char) = (unsigned char)number;
    else
        ReportError(PROGRAM_ERROR_VALUE);
}

// Original: ADVDRV.DLL 0x20614c50
// FUNCTION: ADVDRV 0x20614c50
void SetShort(const Variable* variable, double value)
{
    unsigned number = (int)value;

    if (number >= (unsigned)variable->first && number <= (unsigned)variable->second)
        FIELD(unsigned short) = (unsigned short)number;
    else
        ReportError(PROGRAM_ERROR_VALUE);
}

// Original: ADVDRV.DLL 0x20614c90
// FUNCTION: ADVDRV 0x20614c90
void SetInteger(const Variable* variable, double value)
{
    unsigned number = (int)value;

    if (number >= (unsigned)variable->first && number <= (unsigned)variable->second)
        FIELD(unsigned) = number;
    else
        ReportError(PROGRAM_ERROR_VALUE);
}

// The next three store first for true and second for false.
// Original: ADVDRV.DLL 0x20614cc0
// FUNCTION: ADVDRV 0x20614cc0
void SetByteFlag(const Variable* variable, double value)
{
    FIELD(char) = (char)(value != 0.0 ? variable->first : variable->second);
}

// Original: ADVDRV.DLL 0x20614d00
// FUNCTION: ADVDRV 0x20614d00
void SetShortFlag(const Variable* variable, double value)
{
    FIELD(short) = (short)(value != 0.0 ? variable->first : variable->second);
}

// Original: ADVDRV.DLL 0x20614d40
// FUNCTION: ADVDRV 0x20614d40
void SetIntegerFlag(const Variable* variable, double value)
{
    FIELD(int) = value != 0.0 ? variable->first : variable->second;
}

// Original: ADVDRV.DLL 0x20614d80
// FUNCTION: ADVDRV 0x20614d80
void SetAngle(const Variable* variable, double value)
{
    if (value >= 360.0) {
        value = fmod(value, 360.0);
    } else if (value <= 0.0) {
        if (value <= -360.0)
            value = fmod(value, 360.0);
        value += 360.0;
    }
    FIELD(unsigned short) = (unsigned short)ImportTable.utility.link->roundToUnsigned(value * (65536.0 / 360.0));
}

// Original: ADVDRV.DLL 0x20614e00
// FUNCTION: ADVDRV 0x20614e00
void SetFlaps(const Variable* variable, double value)
{
    if (value >= 0.0 && value <= 1.0)
        ImportTable.api.link->application_event_immediate(EVENT_SET_FLAPS, (int)(value * 16383.0));
    else
        ReportError(PROGRAM_ERROR_VALUE);
}

// Original: ADVDRV.DLL 0x20614e50
// FUNCTION: ADVDRV 0x20614e50
void SetGear(const Variable* variable, double value)
{
    if (value == 0.0 || value == 1.0)
        ImportTable.api.link->application_event_immediate(EVENT_SET_GEAR, (int)value);
    else
        ReportError(PROGRAM_ERROR_VALUE);
}

// Megahertz
// Original: ADVDRV.DLL 0x20614ea0
// FUNCTION: ADVDRV 0x20614ea0
void SetComFrequency(const Variable* variable, double value)
{
    unsigned rest;
    unsigned number;
    unsigned short frequency;

    if (value >= 118.0 && value <= 136.95001) {
        frequency = 0;
        rest = ImportTable.utility.link->roundToUnsigned(value * 1000.0) % 100;
        if (rest == 50) {
            frequency = 5;
        } else if (ImportTable.global.state->radios_25_khz) {
            if (rest == 25)
                frequency = 2;
            else if (rest == 75)
                frequency = 7;
        }
        if (frequency || !rest) {
            number = (int)(value * 10.0);
            frequency |= (number % 10 & 15) << 4;
            number /= 10;
            frequency |= (number % 10 & 15) << 8;
            number /= 10;
            frequency |= (number % 10 & 15) << 12;
            ImportTable.api.link->application_event_immediate(EVENT_SET_COM, frequency);
            return;
        }
    }
    ReportError(PROGRAM_ERROR_VALUE);
}

// Original: ADVDRV.DLL 0x20614fb0
// FUNCTION: ADVDRV 0x20614fb0
void SetNavFrequency(const Variable* variable, double value)
{
    unsigned frequency;

    if (value >= 108.0 && value <= 117.95001) {
        frequency = ToDecimalDigits(ImportTable.utility.link->roundToUnsigned((value - 100.0) * 100.0));
        if (!(frequency & 15) || (frequency & 15) == 5) {
            if (variable->first == 1)
                ImportTable.api.link->application_event_immediate(EVENT_SET_NAV1, frequency);
            else if (variable->first == 2)
                ImportTable.api.link->application_event_immediate(EVENT_SET_NAV2, frequency);
            return;
        }
    }
    ReportError(PROGRAM_ERROR_VALUE);
}

// Four decimal digits of four bits each
// Original: ADVDRV.DLL 0x20615050
// FUNCTION: ADVDRV 0x20615050
unsigned short ToDecimalDigits(unsigned number)
{
    unsigned short digits;

    digits = number % 10 & 15;
    number /= 10;
    digits |= (number % 10 & 15) << 4;
    number /= 10;
    digits |= (number % 10 & 15) << 8;
    number /= 10;
    digits |= (number % 10 & 15) << 12;
    return digits;
}

// Original: ADVDRV.DLL 0x206150c0
// FUNCTION: ADVDRV 0x206150c0
void SetAdfFrequency(const Variable* variable, double value)
{
    int extended;
    unsigned number;
    unsigned tenths;
    unsigned short digits;

    if (value >= 200.0 && value <= 1699.9001) {
        extended = ImportTable.global.state->adf_500_hz;
        if (extended || value <= 999.0001) {
            number = (int)value;
            tenths = (int)((value - (int)number) * 10.0);
            if (extended || !tenths) {
                digits = ToDecimalDigits(number);
                ImportTable.global.state->adf_freq = digits & 0xfff;
                if (ImportTable.global.state->adf_500_hz) {
                    ImportTable.global.state->adf_ext_freq = tenths;
                    ImportTable.global.state->adf_ext_freq |= (digits >> 4) & 0xf00;
                }
                ImportTable.global.state->get_adf |= 2;
                return;
            }
        }
    }
    ReportError(PROGRAM_ERROR_VALUE);
}

// Original: ADVDRV.DLL 0x206151b0
// FUNCTION: ADVDRV 0x206151b0
void SetObi(const Variable* variable, double value)
{
    int direction = (int)value;

    if (direction > 360) {
        ReportError(PROGRAM_ERROR_VALUE);
        return;
    }
    if (direction == 360)
        direction = 0;
    if (variable->first == 1)
        ImportTable.api.link->application_event_immediate(EVENT_SET_OBI1, direction);
    else if (variable->first == 2)
        ImportTable.api.link->application_event_immediate(EVENT_SET_OBI2, direction);
}

// Original: ADVDRV.DLL 0x20615210
// FUNCTION: ADVDRV 0x20615210
void SetInstrumentWorking(const Variable* variable, double value)
{
    char* state = &FIELD(char);

    if (*state != INSTRUMENT_MISSING) {
        if (value != 0.0 && value != 1.0)
            ReportError(PROGRAM_ERROR_VALUE);
        else
            *state = value != 0.0;
    }
}

// Four octal digits. The digit 9 is refused as well, since it contains the bit of 8.
// Original: ADVDRV.DLL 0x20615270
// FUNCTION: ADVDRV 0x20615270
void SetTransponderCode(const Variable* variable, double value)
{
    unsigned short code;

    if (value >= 0.0 && value <= 7777.0) {
        code = ToDecimalDigits((int)value);
        if (!(code & 0x8888)) {
            ImportTable.api.link->application_event_immediate(EVENT_SET_TRANSPONDER, code);
            return;
        }
    }
    ReportError(PROGRAM_ERROR_VALUE);
}

// Original: ADVDRV.DLL 0x206152d0
// FUNCTION: ADVDRV 0x206152d0
void SendSwitchEvent(const Variable* variable, double value)
{
    ImportTable.api.link->application_event_immediate(value != 0.0 ? variable->first : variable->second, 0);
}

// Original: ADVDRV.DLL 0x20615310
// FUNCTION: ADVDRV 0x20615310
void SetAutopilotAltitude(const Variable* variable, double value)
{
    if (value > 100000.0) {
        ReportError(PROGRAM_ERROR_VALUE);
        value = 100000.0;
    }
    FIELD(unsigned) = ImportTable.utility.link->roundToUnsigned(value * FEET_TO_AUTOPILOT);
}

// Original: ADVDRV.DLL 0x20615360
// FUNCTION: ADVDRV 0x20615360
void SetHour(const Variable* variable, double value)
{
    int number = (int)value;

    if (number >= 0 && number <= 23) {
        ImportTable.global.state->clock_hour = (unsigned char)number;
        ImportTable.main.link->updateTimeZone(TRUE, ImportTable.global.state->zulu_day);
        ImportTable.main.link->updateClockReadout();
    } else {
        ReportError(PROGRAM_ERROR_VALUE);
    }
}

// Original: ADVDRV.DLL 0x206153b0
// FUNCTION: ADVDRV 0x206153b0
void SetMinute(const Variable* variable, double value)
{
    int number = (int)value;

    if (number >= 0 && number <= 59) {
        ImportTable.global.state->clock_minute = (unsigned char)number;
        ImportTable.main.link->updateTimeZone(TRUE, ImportTable.global.state->zulu_day);
        ImportTable.main.link->updateClockReadout();
    } else {
        ReportError(PROGRAM_ERROR_VALUE);
    }
}

// Original: ADVDRV.DLL 0x20615400
// FUNCTION: ADVDRV 0x20615400
void SetSecond(const Variable* variable, double value)
{
    int number = (int)value;

    if (number >= 0 && number <= 59)
        ImportTable.global.state->clock_second = (unsigned char)number;
    else
        ReportError(PROGRAM_ERROR_VALUE);
}

// Original: ADVDRV.DLL 0x20615430
// FUNCTION: ADVDRV 0x20615430
void SetThrottle(const Variable* variable, double value)
{
    if (value <= 1.0 && value >= -1.0) {
        ImportTable.api.link->application_event_immediate(EVENT_SET_THROTTLE1 - 1 + variable->first,
            (int)(value > 0.0 ? value * 16383.0 : -ImportTable.global.state->throttle_lower_limit * value));
    } else {
        ReportError(PROGRAM_ERROR_VALUE);
    }
}

// Original: ADVDRV.DLL 0x206154c0
// FUNCTION: ADVDRV 0x206154c0
void SetElevatorTrim(const Variable* variable, double value)
{
    if (value <= 1.0 && value >= -1.0)
        ImportTable.api.link->application_event_immediate(EVENT_SET_ELEVATOR_TRIM, ImportTable.utility.link->roundToInteger(value * 16384.0));
    else
        ReportError(PROGRAM_ERROR_VALUE);
}

// Reading resets the flag.
// Original: ADVDRV.DLL 0x20615520
// FUNCTION: ADVDRV 0x20615520
double GetAxisKeyPressed(const Variable* variable)
{
    int pressed = g_axisKeyPressed;

    g_axisKeyPressed = FALSE;
    return pressed;
}

// Variables of the mission. Their meaning is unknown.
// Original: ADVDRV.DLL 0x20615540
// FUNCTION: ADVDRV 0x20615540
double GetMissionFlagB0(const Variable* variable)
{
    int flagB0;
    int flagB4;

    ImportTable.missions.link->getFlags(&flagB0, &flagB4);
    return flagB0;
}

// Original: ADVDRV.DLL 0x20615570
// FUNCTION: ADVDRV 0x20615570
double GetMissionFlagB4(const Variable* variable)
{
    int flagB0;
    int flagB4;

    ImportTable.missions.link->getFlags(&flagB0, &flagB4);
    return flagB4;
}

// Original: ADVDRV.DLL 0x206155a0
// FUNCTION: ADVDRV 0x206155a0
double GetMissionValueBC(const Variable* variable)
{
    return ImportTable.missions.link->getValueBC();
}

// Original: ADVDRV.DLL 0x206155c0
// FUNCTION: ADVDRV 0x206155c0
double GetMissionValue7C(const Variable* variable)
{
    return ImportTable.missions.link->getValue7c();
}

// Original: ADVDRV.DLL 0x206155e0
// FUNCTION: ADVDRV 0x206155e0
void SetMissionFlagB0(const Variable* variable, double value)
{
    ImportTable.missions.link->setFlagB0(value != 0.0);
}

// Original: ADVDRV.DLL 0x20615620
// FUNCTION: ADVDRV 0x20615620
void SetMissionFlagB4(const Variable* variable, double value)
{
    ImportTable.missions.link->setFlagB4(value != 0.0);
}

// Original: ADVDRV.DLL 0x20615660
// FUNCTION: ADVDRV 0x20615660
void SetMissionValueBC(const Variable* variable, double value)
{
    ImportTable.missions.link->setValueBC(value != 0.0);
}
