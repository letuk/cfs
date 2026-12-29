#ifndef ADVDRV_VARIABLE_ACCESS_H
#define ADVDRV_VARIABLE_ACCESS_H

typedef struct Variable Variable;
struct Variable {
    double (*get)(const Variable* variable);
    void (*set)(const Variable* variable, double value); // Null for read-only variables
    int offset; // In GLOBAL, or an address for the variables of the interpreter
    int first; // Parameters of the access functions
    int second;
};
typedef char CheckVariable[sizeof(Variable) == 20 ? 1 : -1];

double GetByte(const Variable* variable); // 0x20613ea0
double GetShort(const Variable* variable); // 0x20613ec0
double GetInteger(const Variable* variable); // 0x20613ee0
double GetByteFlag(const Variable* variable); // 0x20613f10
double GetShortFlag(const Variable* variable); // 0x20613f30
double GetInvertedShortFlag(const Variable* variable); // 0x20613f50
double GetIntegerFlag(const Variable* variable); // 0x20613f70
double GetShortFraction(const Variable* variable); // 0x20613f90
double GetByteRatio(const Variable* variable); // 0x20613fc0
double GetShortRatio(const Variable* variable); // 0x20613ff0
double GetIntegerRatio(const Variable* variable); // 0x20614020
double GetByteBits(const Variable* variable); // 0x20614050
double GetShortBits(const Variable* variable); // 0x20614080
double GetPositionLatitude(const Variable* variable); // 0x206140b0
double GetPositionLongitude(const Variable* variable); // 0x206140d0
double GetWeatherAltitude(const Variable* variable); // 0x206140f0
double GetGroundAltitude(const Variable* variable); // 0x20614130
double GetAltitude(const Variable* variable); // 0x20614160
double GetAutopilotAltitude(const Variable* variable); // 0x20614190
double GetBank(const Variable* variable); // 0x206141c0
double GetPitch(const Variable* variable); // 0x206141e0
double GetMagneticHeading(const Variable* variable); // 0x20614200
double GetMagneticDirection(const Variable* variable); // 0x20614240
double GetSignedAngle(const Variable* variable); // 0x20614270
double GetAngle(const Variable* variable); // 0x206142a0
double GetAngleOfAttack(const Variable* variable); // 0x206142d0
double GetRadioFrequency(const Variable* variable); // 0x20614300
double GetAdfFrequency(const Variable* variable); // 0x206143b0
double GetPressure(const Variable* variable); // 0x20614470
double GetTemperature(const Variable* variable); // 0x206144a0
double GetFuel(const Variable* variable); // 0x206144d0
double GetVorLatitude(const Variable* variable); // 0x20614510
double GetVorLongitude(const Variable* variable); // 0x20614550
double GetVorAltitude(const Variable* variable); // 0x20614590
double GetVorBearing(const Variable* variable); // 0x206145d0
double GetLocalizerDirection(const Variable* variable); // 0x20614640
double GetGlideSlope(const Variable* variable); // 0x20614690
double GetObi(const Variable* variable); // 0x206146f0
double GetStationBits(const Variable* variable); // 0x20614720
double GetDmeDistance(const Variable* variable); // 0x20614750
double IsAdfReceived(const Variable* variable); // 0x206147c0
double GetAdfLatitude(const Variable* variable); // 0x206147f0
double GetAdfLongitude(const Variable* variable); // 0x20614820
double GetAdfAltitude(const Variable* variable); // 0x20614850
double GetAdfBearing(const Variable* variable); // 0x20614890
double GetProgramValue(const Variable* variable); // 0x206148e0
void SetProgramFlag(const Variable* variable, double value); // 0x206148f0
double GetRandom(const Variable* variable); // 0x20614920
double GetElapsedTime(const Variable* variable); // 0x20614930
double GetVerticalSpeed(const Variable* variable); // 0x20614960
double IsInstrumentWorking(const Variable* variable); // 0x20614980
double GetTransponderCode(const Variable* variable); // 0x206149b0
double GetGroundTrack(const Variable* variable); // 0x20614a40
double GetThrottle(const Variable* variable); // 0x20614bb0
double GetSoundPlaying(const Variable* variable); // 0x20614c00
void SetByte(const Variable* variable, double value); // 0x20614c20
void SetShort(const Variable* variable, double value); // 0x20614c50
void SetInteger(const Variable* variable, double value); // 0x20614c90
void SetByteFlag(const Variable* variable, double value); // 0x20614cc0
void SetShortFlag(const Variable* variable, double value); // 0x20614d00
void SetIntegerFlag(const Variable* variable, double value); // 0x20614d40
void SetAngle(const Variable* variable, double value); // 0x20614d80
void SetFlaps(const Variable* variable, double value); // 0x20614e00
void SetGear(const Variable* variable, double value); // 0x20614e50
void SetComFrequency(const Variable* variable, double value); // 0x20614ea0
void SetNavFrequency(const Variable* variable, double value); // 0x20614fb0
void SetAdfFrequency(const Variable* variable, double value); // 0x206150c0
void SetObi(const Variable* variable, double value); // 0x206151b0
void SetInstrumentWorking(const Variable* variable, double value); // 0x20615210
void SetTransponderCode(const Variable* variable, double value); // 0x20615270
void SendSwitchEvent(const Variable* variable, double value); // 0x206152d0
void SetAutopilotAltitude(const Variable* variable, double value); // 0x20615310
void SetHour(const Variable* variable, double value); // 0x20615360
void SetMinute(const Variable* variable, double value); // 0x206153b0
void SetSecond(const Variable* variable, double value); // 0x20615400
void SetThrottle(const Variable* variable, double value); // 0x20615430
void SetElevatorTrim(const Variable* variable, double value); // 0x206154c0
double GetAxisKeyPressed(const Variable* variable); // 0x20615520
double GetMissionFlagB0(const Variable* variable); // 0x20615540
double GetMissionFlagB4(const Variable* variable); // 0x20615570
double GetMissionValueBC(const Variable* variable); // 0x206155a0
double GetMissionValue7C(const Variable* variable); // 0x206155c0
void SetMissionFlagB0(const Variable* variable, double value); // 0x206155e0
void SetMissionFlagB4(const Variable* variable, double value); // 0x20615620
void SetMissionValueBC(const Variable* variable, double value); // 0x20615660

#endif
