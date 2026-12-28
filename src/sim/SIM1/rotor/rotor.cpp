#include <math.h>
#include "module/state.h"
#include "dynamics/airdata.h"
#include "dynamics/motion.h"
#include "dynamics/tables.h"

extern double g_airDensity, g_dynamicPressure, g_sideslip, g_verticalAirAngle;
extern double g_inverse65535, g_radiansPerAngleUnit, g_degreesPerRadian, g_scale16383;
extern double g_aeroX, g_aeroY, g_aeroZ, g_aeroPitch, g_aeroBank, g_aeroHeading;
extern double g_rotorSpeed, g_rotorForward, g_rotorLateral, g_rotorBeta, g_rotorAlpha;
extern double g_rotorVerticalAngle, g_rotorPressure, g_rotorRate, g_nominalRotorRate;
extern double g_rotorX, g_rotorY, g_rotorZ, g_rotorPitch, g_rotorRoll, g_rotorYaw;
extern double g_rotorRadius, g_tailRotorRate, g_collectivePitch, g_rotorThrottle;
extern double g_mainRotorTorque, g_tailTorque, g_mainRotorThrust, g_mainBladeInertia, g_mainThrustScale;
extern int g_rotorEngineRunning;
void UpdateRotorControls();
void ComputeRotorAirframe();
void ComputeMainRotor();
void ComputeTailRotor();
void ResolveRotorForces();
void SyncRotorEngines();

// GLOBAL: SIM1 0x22021248
double g_rotorDrivePower = 162.0;
// GLOBAL: SIM1 0x22021cb0
double g_rotorOilTemperature;
// GLOBAL: SIM1 0x22021cb8
double g_rotorOilPressure;
// GLOBAL: SIM1 0x22021cc0
double g_transmissionTemperature;
// GLOBAL: SIM1 0x22021cc8
double g_transmissionPressure;
// GLOBAL: SIM1 0x22021cd0
double g_rotorElectricLoad;
// GLOBAL: SIM1 0x22021cd8
double g_rotorFuelPressure;
// GLOBAL: SIM1 0x22021ce8
double g_rotorN1;
// GLOBAL: SIM1 0x22021cf0
double g_rotorN2;
// GLOBAL: SIM1 0x22021cf8
double g_rotorRateFraction;
// GLOBAL: SIM1 0x22021d00
double g_rotorTorqueIndication;
// GLOBAL: SIM1 0x22021d08
double g_turbineTemperature;
// GLOBAL: SIM1 0x22021d28
double g_rotorVertical;
// GLOBAL: SIM1 0x22021d40
double g_rotorBank;
// GLOBAL: SIM1 0x22021d58
double g_rotorFuelCommand;
// GLOBAL: SIM1 0x22021d60
double g_previousDrivePower;
// GLOBAL: SIM1 0x22021d68
double g_previousTurbineTemperature;

// GLOBAL: SIM1 0x220210a0
AircraftCurve<6> g_rotorPowerByFuel = { 6, {
    {62, 0}, {110, 78.6}, {152, 161.5}, {196, 240.1}, {214, 276.7}, {247.3, 344.7}
} };
// GLOBAL: SIM1 0x22021108
AircraftCurve<6> g_rotorFuelByPower = { 6, {
    {0, 62}, {78.6, 110}, {161.5, 152}, {240.1, 196}, {276.7, 214}, {344.7, 247.3}
} };
// GLOBAL: SIM1 0x22021170
AircraftCurve<6> g_turbineRpmByFuel = { 6, {
    {62, 32900}, {110, 41300}, {152, 45700}, {196, 48700}, {214, 49400}, {247, 50700}
} };
// GLOBAL: SIM1 0x220211d8
AircraftCurve<6> g_turbineTemperatureByRpm = { 6, {
    {32900, 438}, {41300, 518.3}, {45700, 571.1}, {48700, 646}, {49400, 670}, {50700, 714}
} };

// Original: SIM1.sim 0x2201a480
// FUNCTION: SIM1 0x2201a480
void UpdateRotorDrive()
{
    double temperatureScale = sqrt(g_temperatureRatio);
    double pitch = g_degreesPerRadian * g_collectivePitch;
    double load = (g_mainRotorTorque + g_tailTorque) * 0.3377 / g_pressureRatio;
    double pitchSquared = pitch * pitch;
    double tipSpeed = g_rotorRadius * g_rotorRate;
    if (load < 0.0)
        load = 0.0;

    if (g_rotorThrottle >= 0.95 && g_rotorRate > 39.5) {
        double demand = LookupCurve((const Curve*)&g_rotorFuelByPower, load);
        g_rotorFuelCommand -= (g_rotorFuelCommand - demand) * 0.10094637223974763;
        g_rotorDrivePower = LookupCurve((const Curve*)&g_rotorPowerByFuel, g_rotorFuelCommand);
        g_rotorRate = g_nominalRotorRate - (g_rotorDrivePower - load) * -0.625 /
            (g_mainBladeInertia * g_mainThrustScale);
        if (g_rotorRate > g_nominalRotorRate)
            g_rotorRate = g_nominalRotorRate;
        g_rotorN2 = g_rotorRate * 0.024178;
        double torqueBase = tipSpeed * tipSpeed * g_airDensity * g_rotorRadius * 0.02016 - 0.4;
        double torqueScale = pitch * 5.650000000000001e-05 + pitchSquared * pitch * 9.019999999999999e-07 +
            pitchSquared * 2.2100000000000002e-05 + 0.0007699 - (1.0 - g_rotorThrottle) * 0.000541;
        g_rotorTorqueIndication = torqueBase * torqueScale;
    } else {
        double targetRate = g_rotorThrottle * 15.72 + 25.64;
        load = (fabs(g_mainRotorTorque) + fabs(g_tailTorque)) * 0.3377 / g_pressureRatio;
        double maxFuel = 100.0 + g_rotorThrottle * 113.0;
        g_rotorFuelCommand += (targetRate - g_rotorRate) * 10.3125;
        if (g_rotorFuelCommand > maxFuel)
            g_rotorFuelCommand = maxFuel;
        if (g_rotorFuelCommand < 0.0)
            g_rotorFuelCommand = 0.0;
        g_rotorDrivePower = LookupCurve((const Curve*)&g_rotorPowerByFuel, g_rotorFuelCommand);
        double maxPower = 66.0 + g_rotorThrottle * 95.0;
        if (g_rotorDrivePower > maxPower)
            g_rotorDrivePower = maxPower;
        if (g_rotorVertical > 0.0)
            g_rotorDrivePower += g_rotorRate / g_nominalRotorRate * g_rotorSpeed *
                g_mainRotorThrust * (1.0 / 300.0);
        g_rotorDrivePower = (g_previousDrivePower + g_rotorDrivePower) * 0.5;
        g_rotorRate -= (g_rotorDrivePower - load) * -0.625 / (g_mainBladeInertia * g_mainThrustScale);
        if (g_rotorRate > 41.36)
            g_rotorRate = 41.36;
        else if (g_rotorRate <= 15.64)
            g_rotorRate = 15.64;
        g_rotorN2 = targetRate * 0.024178;
        if (g_rotorRate < targetRate)
            g_rotorRate = targetRate;
        g_rotorEngineRunning = g_rotorRate > 0.0;
        double torqueScale = 0.00065427 + g_rotorThrottle * 0.000122884;
        double torqueBase = tipSpeed * tipSpeed * g_airDensity * g_rotorRadius * 0.02016 - 0.34;
        g_rotorTorqueIndication = torqueBase * torqueScale;
        g_previousDrivePower = g_rotorDrivePower;
    }
    g_tailRotorRate = g_rotorRate * 6.48101;
    g_rotorOilPressure = g_rotorRate * 2.9;
    g_transmissionPressure = g_rotorRate * 1.088;
    g_rotorOilTemperature = 70.0;
    g_transmissionTemperature = 50.0;
    g_rotorElectricLoad = 4.0;
    g_rotorFuelPressure = 1.5;

    double fuel = LookupCurve((const Curve*)&g_rotorFuelByPower, g_rotorTorqueIndication * 317.0);
    double rpm = LookupCurve((const Curve*)&g_turbineRpmByFuel, fuel);
    double temperature = LookupCurve((const Curve*)&g_turbineTemperatureByRpm, rpm) * g_temperatureRatio;
    g_rotorRateFraction = g_rotorRate * 0.024178;
    g_turbineTemperature = g_previousTurbineTemperature -
        (g_previousTurbineTemperature - temperature) * 0.25;
    g_rotorN1 = rpm * temperatureScale * 0.000019724;
    g_previousTurbineTemperature = temperature;
    ImportTable.global->eng1.fuel_vars.fuelflow_pph = fuel * temperatureScale * g_pressureRatio;
    SyncRotorEngines();
}

// Original: SIM1.sim 0x2201a1d0
// FUNCTION: SIM1 0x2201a1d0
void ComputeRotorAerodynamics()
{
    g_rotorSpeed = g_airSpeed > 0.01 ? g_airSpeed : 0.01;
    g_rotorForward = g_airForward;
    g_rotorLateral = g_airLateral;
    g_rotorVertical = -g_airVertical;
    g_rotorBeta = g_sideslip;
    g_rotorVerticalAngle = g_verticalAirAngle;
    g_rotorPressure = g_dynamicPressure;
    g_rotorAlpha = g_angleOfAttack;
    g_rotorBank = -(ImportTable.state->attitude[1] * g_inverse65535 * g_radiansPerAngleUnit);
    UpdateRotorControls();
    ComputeRotorAirframe();
    ComputeMainRotor();
    ComputeTailRotor();
    ResolveRotorForces();
    UpdateRotorDrive();

    // Convert rotor axes to the body axes used by SumForcesAndMoments.
    g_aeroX = g_rotorY;
    g_aeroY = -g_rotorZ;
    g_aeroZ = g_rotorX;
    g_aeroBank = -g_rotorRoll;
    g_aeroPitch = -g_rotorPitch;
    g_aeroHeading = g_rotorYaw;

    ENG& engine = ImportTable.global->eng1;
    engine.n2_rpm = (unsigned short)(g_scale16383 * g_rotorN2);
    engine.n1_rpm = (unsigned short)(g_scale16383 * g_rotorN1);
    engine.oil_tmp = (unsigned short)(g_scale16383 * g_rotorOilTemperature * (1.0 / 140.0));
    engine.oil_prs = (unsigned short)(g_scale16383 * g_rotorOilPressure * (1.0 / 55.0));
    engine.rotor_rpm = (unsigned long)(g_scale16383 * g_rotorRateFraction);
    engine.tot_ind = (unsigned long)(g_scale16383 * g_turbineTemperature);
    engine.torque_ind = (unsigned long)(g_scale16383 * g_rotorTorqueIndication);
    engine.Wfpress_ind = (unsigned long)(g_scale16383 * g_rotorFuelPressure);
    engine.xmsn_temperature = (unsigned long)(g_scale16383 * g_transmissionTemperature);
    engine.xmsn_pressure = (unsigned long)(g_scale16383 * g_transmissionPressure);
    engine.electric_load = (unsigned long)(g_scale16383 * g_rotorElectricLoad);
}
