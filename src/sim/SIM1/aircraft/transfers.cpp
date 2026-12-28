#include <fs6/fs6api.h>
#include "air_file.h"
#include "parameters.h"
#include "autopilot/autopilot.h"
#include "engine/runtime.h"
#include "fuel/tanks.h"

// Shared AIR transfer destinations. VC5 loads these as
// words in their consumers when the definitions reside in a separate unit.
// GLOBAL: SIM1 0x22026020
unsigned short g_rpmRange;
// GLOBAL: SIM1 0x22025ac2
unsigned short g_baseRpm;
// GLOBAL: SIM1 0x22024dc2
unsigned short g_referenceSpeedKnots;
// GLOBAL: SIM1 0x22024210
unsigned short g_airspeedScale;
// GLOBAL: SIM1 0x22027660
unsigned short g_brakeStrength;
// GLOBAL: SIM1 0x220275f0
unsigned short g_n1Scale;

extern int g_initialPitchUnits;
extern int g_autoSpoilers;
extern int g_autoBrakes;
extern int g_defaultVerticalSpeed;
extern int g_flareEnabled;
extern int g_spoilerons;
extern double g_spoilerFlapThreshold;
extern double g_spoilerDeadband;
extern double g_spoilerGain;
extern int g_gearWarningEnabled;
extern int g_gearWarningThrottle;
extern double g_gearWarningFlap;
extern double g_gearWarningMinFlap;
extern int g_reportStall;
extern AircraftCurve<7> g_pitchByElevator;
extern AircraftCurve<7> g_rollByAileron;
extern AircraftCurve<11> g_groundEffect;
extern AircraftCurve<17> g_liftByMach;
extern AircraftCurve<47> g_liftByAlpha;
extern AircraftCurve<9> g_rollBetaByAlpha;
extern AircraftCurve<9> g_rollRateByAlpha;
extern AircraftCurve<9> g_yawBetaByAlpha;
extern AircraftCurve<9> g_yawRateByAlpha;
extern AircraftCurve<47> g_pitchByAlpha;
extern short g_machLiftElevator[17];
extern short g_machLiftAlphaRate[17];
extern short g_machLiftPitchRate[17];
extern short g_machLiftIncidence[17];
extern short g_machPitchElevator[17];
extern short g_machPitchAlphaRate[17];
extern short g_machPitchRate[17];
extern short g_machPitchIncidence[17];
extern short g_machBaseDrag[17];
extern short g_machPitchBias[17];
extern short g_machSideBeta[17];
extern short g_machSideRudder[17];
extern short g_machSideHeadingRate[17];
extern short g_machSideBankRate[17];
extern short g_machRollBeta[17];
extern short g_machRollRudder[17];
extern short g_machRollAileron[17];
extern short g_machRollHeadingRate[17];
extern short g_machRollBankRate[17];
extern short g_machYawBeta[17];
extern short g_machYawRudder[17];
extern short g_machYawAileron[17];
extern short g_machYawHeadingRate[17];
extern short g_machYawBankRate[17];
extern unsigned g_ratedHorsepower;
extern unsigned short g_rpmScale;
extern int g_useLocalEngines;
extern double g_cylinderDisplacement;
extern double g_compressionRatio;
extern unsigned g_cylinderCount;
extern double g_ratedRpm;
extern double g_powerReference;
extern int g_loadSensitiveFuel;
extern int g_coolingType;
extern double g_starterGain;
extern int g_supercharged;
extern double g_maxManifoldPressure;
extern double g_minManifoldPressure;
extern double g_boostRatio;
extern int g_boostType;
extern double g_extraBoost;
extern double g_extraPressure;
extern int g_autoStartMixture;
extern int g_forceIgnition;
extern int g_propellerEnabled;
extern double g_propellerDiameter;
extern double g_propellerInertia;
extern double g_maxPitch;
extern double g_minPitch;
extern double g_minGovernedRpm;
extern double g_governorGain;
extern double g_propellerRatio;
extern double g_fixedPitch;
extern double g_staticBlendSpeed;
extern AircraftCurve<2> g_throttlePressure;
extern AircraftCurve<5> g_combustionEfficiency;
extern AircraftCurve<5> g_torqueEfficiency;
extern AircraftCurve<5> g_engineFriction;
extern PropellerGrid<169> g_efficiencyGrid;
extern PropellerGrid<171> g_powerGrid;
extern unsigned g_maxIndicatedSpeed;
extern short g_airspeedBias;
extern double g_flapSeconds;
extern double g_spoilerSeconds;
extern unsigned g_emptyWeight;
extern short g_stallAngleUnits;
extern short g_cleanLoadLimit;
extern short g_negativeLoadLimit;
extern short g_flapLoadLimit;
extern short g_flapNegativeLoadLimit;
extern unsigned short g_rawBaseDrag;
extern unsigned short g_rawFlapDrag;
extern unsigned short g_rawGearDrag;
extern unsigned short g_rawSpoilerDrag;
extern short g_rawZeroLiftUnits;
extern int g_rawLiftAlphaRate;
extern int g_rawLiftPitchRate;
extern short g_rawLiftElevator;
extern short g_rawLiftIncidence;
extern double g_flapLiftCoefficient;
extern double g_liftSpoiler;
extern short g_rawRollBeta;
extern short g_rawRollAileron;
extern int g_rawRollRudder;
extern int g_rawRollBankRate;
extern int g_rawRollHeadingRate;
extern double g_rollSpoiler;
extern int g_rawPitchBias;
extern int g_rawPitchAlphaRate;
extern int g_rawPitchElevator;
extern int g_rawPitchIncidence;
extern int g_rawPitchRate;
extern double g_pitchTailControl;
extern double g_pitchTailRate;
extern double g_rawPitchTrim;
extern double g_pitchFlap;
extern double g_pitchGear;
extern double g_pitchSpoiler;
extern int g_rawYawBeta;
extern short g_rawYawAileron;
extern int g_rawYawRudder;
extern double g_yawTailControl;
extern double g_yawTailRate;
extern int g_rawYawBankRate;
extern short g_rawYawHeadingRate;
extern int g_rawYawAsymmetry;
extern short g_rawSideBeta;
extern short g_rawSideRudder;
extern int g_rawSideBankRate;
extern int g_rawSideHeadingRate;
extern unsigned g_wingArea;
extern unsigned short g_spanInches;
extern unsigned short g_chordInches;
extern short g_incidenceUnits;
extern short g_wingTwistUnits;
extern unsigned g_rawDragFactor;
extern unsigned short g_rawDragMode;
extern short g_liftOffsetUnits;
extern short g_lateralArmInches;
extern double g_elevatorForceScale;
extern double g_aileronForceScale;
extern double g_positiveElevatorTravel;
extern double g_negativeElevatorTravel;
extern double g_negativeAileronTravel;
extern double g_positiveAileronTravel;
extern double g_rudderTravel;
extern double g_trimTravel;
extern int g_rawTrimEnabled;
extern double g_alphaForceFactor;
extern double g_elevatorForceFactor;
extern double g_trimForceFactor;
extern double g_pitchForceGain;
extern double g_aileronForceFactor;
extern double g_rollForceGain;
extern double g_fullFlap;
extern double g_fullSpoiler;
extern Controller g_bankController;
extern Controller g_headingController;
extern Controller g_verticalController;
extern Controller g_pitchController;
extern Controller g_courseController;
extern Controller g_beamController;
extern Controller g_glideController;
extern Controller g_pitchRateController;
extern Controller g_yawDamper;
extern Controller g_landingYaw;
extern Controller g_landingBank;
extern Controller g_rollRateController;
extern Controller g_speedController;
extern Controller g_rpmController;
extern double g_highSpeedBankLimit;
extern double g_lowSpeedBankLimit;
extern double g_bankHighSpeed;
extern double g_bankLowSpeed;
extern short g_maxCommandPitch;
extern short g_minCommandPitch;
extern unsigned g_bankTrimFactor;
extern unsigned g_ratedThrust;
extern unsigned g_emptyBankInertia;
extern unsigned g_emptyPitchInertia;
extern unsigned g_emptyHeadingInertia;
extern unsigned g_emptyProductInertia;
extern int g_steeringEnabled;
extern ContactPoint g_centerWheel;
extern ContactPoint g_leftWheel;
extern ContactPoint g_rightWheel;
extern ContactPoint g_contact2;
extern ContactPoint g_contact6;
extern ContactPoint g_contact7;
extern ContactPoint g_contact10;
extern ContactPoint g_propellerContact;
extern ContactPoint g_contact8;
extern ContactPoint g_contact9;
extern double g_centerGearSeconds;
extern double g_leftGearSeconds;
extern double g_rightGearSeconds;
extern double g_finArea;
extern double g_finAspectRatio;
extern double g_rotorIncidence;
extern double g_finArm;
extern double g_finHeight;
extern double g_finLiftBias;
extern double g_rotorProfileDrag;
extern double g_finEfficiency;
extern double g_stabilizerArea;
extern double g_stabilizerAspectRatio;
extern double g_stabilizerArm;
extern double g_stabilizerLiftBias;
extern double g_stabilizerDragBias;
extern double g_stabilizerEffectiveness;
extern double g_rotorHeight;
extern double g_rotorRollTrim;
extern double g_rotorPitchTrim;
extern double g_rotorRadius;
extern double g_mainBladeFactor;
extern double g_mainThrustScale;
extern double g_mainBladeInertia;
extern double g_mainBladeChord;
extern double g_mainLiftBias;
extern double g_mainProfileDrag;
extern double g_mainSolidity;
extern double g_rotorReferenceArea;
extern double g_mainAspectRatio;
extern double g_nominalRotorRate;
extern double g_tailRotorArm;
extern double g_tailRadius;
extern double g_tailBladeFactor;
extern double g_tailThrustScale;
extern double g_tailBladeInertia;
extern double g_tailBladeChord;
extern double g_tailLiftSlope;
extern double g_tailProfileDrag;
extern double g_fuselageFrontArea;
extern double g_fuselageSideDrag;
extern double g_fuselageAlphaDrag;
extern double g_fuselageDragBias;
extern double g_fuselageSideArea;
extern double g_fuselageVerticalArea;
extern ActuatorParameters g_actuatorParameters;
extern AircraftCurve<5> g_outputByRpm;
extern double g_rollTrim;
extern double g_yawTrimScale;
extern AircraftCurve<5> g_elevatorByPressure;
extern AircraftCurve<5> g_aileronByPressure;
extern AircraftCurve<5> g_rudderByPressure;
extern AircraftCurve<5> g_rollControlScale;
extern ThrustParameters g_thrustParameters;
extern double g_gyroPitchScale;
extern double g_gyroYawScale;
extern double g_asymmetricThrustArm;
extern int g_gearDrive;
extern int g_flapDrive;
extern FuelTank g_leftMain;
extern FuelTank g_rightMain;
extern FuelTank g_leftAux;
extern FuelTank g_rightAux;
extern FuelTank g_leftTip;
extern FuelTank g_rightTip;
extern FuelTank g_center;
extern FuelTank g_center2;
extern FuelTank g_center3;
extern FuelTank g_external1;
extern FuelTank g_external2;
extern AircraftCurve<5> g_pitchControlByAlpha;
extern AircraftCurve<5> g_pitchIncidenceByAlpha;
extern AircraftCurve<5> g_pitchAlphaRateByAlpha;
extern AircraftCurve<5> g_pitchRateByAlpha;
extern ExhaustParameters g_exhaustParameters;
extern TemperatureParameters g_headParameters;
extern TemperatureParameters g_coolantParameters;
extern TemperatureParameters g_oilParameters;
extern PressureParameters g_oilPressureParameters;
extern PressureParameters g_fuelPressureParameters;

// Unidentified fields are named by their offset in the decoded AIR data.
// GLOBAL: SIM1 0x22026274
int g_airField0300;
// GLOBAL: SIM1 0x22026140
unsigned char g_airField0428[116];
// GLOBAL: SIM1 0x22024b20
short g_legacyMixtureCurve[17];
// GLOBAL: SIM1 0x220273c0
short g_legacyTorqueGrid[81];
// GLOBAL: SIM1 0x22024a00
short g_legacyThrustGrid[81];
// GLOBAL: SIM1 0x220274a0
short g_n1ByFlow[17];
// GLOBAL: SIM1 0x22025f00
short g_airByN1[17];
// GLOBAL: SIM1 0x22024d00
short g_eprByN1[17];
// GLOBAL: SIM1 0x220266c0
short g_n2ByN1[17];
// GLOBAL: SIM1 0x22024c80
short g_pressureByN2[17];
// GLOBAL: SIM1 0x22026560
short g_temperatureByEpr[17];
// GLOBAL: SIM1 0x220266f0
unsigned short g_legacyOilPressureGain;
// GLOBAL: SIM1 0x220259e0
unsigned short g_legacyOilHeatGain;
// GLOBAL: SIM1 0x22025ef0
unsigned short g_legacyOilPressureOffset;
// GLOBAL: SIM1 0x22027594
unsigned short g_legacyOilHeatOffset;
// GLOBAL: SIM1 0x220262a0
unsigned short g_legacyBladeScale;
// GLOBAL: SIM1 0x22024c64
unsigned short g_legacyFixedBlade;
// GLOBAL: SIM1 0x220260e0
unsigned short g_legacyHighBlade;
// GLOBAL: SIM1 0x22027640
unsigned short g_legacyLowBlade;
// GLOBAL: SIM1 0x220275d8
unsigned short g_legacySingleMagPower;
// GLOBAL: SIM1 0x220258ea
unsigned short g_legacyMixtureScale;
// GLOBAL: SIM1 0x22026540
unsigned short g_legacyMixtureLimit;
// GLOBAL: SIM1 0x220265f4
unsigned g_legacyPropellerDiameter;
// GLOBAL: SIM1 0x22023874
unsigned g_legacyEgtScale;
// GLOBAL: SIM1 0x22024212
short g_airField1202;
// GLOBAL: SIM1 0x220261b4
unsigned short g_legacyIdlePower;
// GLOBAL: SIM1 0x22024af8
unsigned short g_legacyPowerRange;
// GLOBAL: SIM1 0x220242da
unsigned short g_legacyCarbHeatPower;
// GLOBAL: SIM1 0x22024d72
unsigned short g_legacyPressureRpmScale;
// GLOBAL: SIM1 0x220264b8
unsigned short g_legacyPowerHeatScale;
// GLOBAL: SIM1 0x22024dd0
double g_legacyPropellerInertia;
// GLOBAL: SIM1 0x22024228
double g_airField126C;
// GLOBAL: SIM1 0x22024220
int g_airField1294;
// GLOBAL: SIM1 0x22027630
unsigned char g_modelCode;
// GLOBAL: SIM1 0x22027478
unsigned char g_airField30E7;
// GLOBAL: SIM1 0x22025eb0
int g_airField3108;
// GLOBAL: SIM1 0x220259f8
double g_airField311E;
// GLOBAL: SIM1 0x220241e8
double g_airField3126;
// GLOBAL: SIM1 0x22024d28
double g_airField312E;
// GLOBAL: SIM1 0x220258e8
short g_airField16F8;
// GLOBAL: SIM1 0x220261d8
short g_airField1704;
// GLOBAL: SIM1 0x22025b10
short g_airField1708;
// GLOBAL: SIM1 0x22024d70
short g_airField170A;
// GLOBAL: SIM1 0x22024d90
short g_airField170C;
// GLOBAL: SIM1 0x22024320
short g_airField170E;
// GLOBAL: SIM1 0x22025da2
short g_airField1712;
// GLOBAL: SIM1 0x220241f8
short g_airField1714;
// GLOBAL: SIM1 0x22025938
short g_airField1718;
// GLOBAL: SIM1 0x22026688
double g_airField31F4;
// GLOBAL: SIM1 0x22021fc0
Controller g_airController;
// GLOBAL: SIM1 0x220266a0
unsigned short g_turbineOilPressureGain;
// GLOBAL: SIM1 0x22026498
unsigned short g_oilHeatGain;
// GLOBAL: SIM1 0x22024de8
short g_turbineOilPressureOffset;
// GLOBAL: SIM1 0x22024308
short g_oilHeatOffset;
// GLOBAL: SIM1 0x220267b4
unsigned short g_coreFraction;
// GLOBAL: SIM1 0x22026260
short g_fuelResponse;
// GLOBAL: SIM1 0x22026272
short g_n1Response;
// GLOBAL: SIM1 0x22025da0
short g_n2Response;
// GLOBAL: SIM1 0x22025392
unsigned short g_turbineLimit;
// GLOBAL: SIM1 0x22024b50
unsigned short g_temperatureScale;
// GLOBAL: SIM1 0x22026130
unsigned g_pressureScale;
// GLOBAL: SIM1 0x220241f0
short g_starterDrive;
// GLOBAL: SIM1 0x22024b08
short g_starterCutoff;
// GLOBAL: SIM1 0x22024ce2
unsigned short g_idleCommand;
// GLOBAL: SIM1 0x22027700
unsigned short g_throttleRange;
// GLOBAL: SIM1 0x22026488
int g_flameoutAltitude;
// GLOBAL: SIM1 0x220246a2
unsigned short g_egtScale;
// GLOBAL: SIM1 0x22024322
unsigned short g_flowScale;
// GLOBAL: SIM1 0x22024304
unsigned g_reverseThrottleScale;
// GLOBAL: SIM1 0x22025a80
int g_legacyCenterPosition[3];
// GLOBAL: SIM1 0x220241d0
int g_legacyMainPosition[3];
// GLOBAL: SIM1 0x220237e0
int g_legacyAuxPosition[3];
// GLOBAL: SIM1 0x22024cf0
int g_legacyTipPosition[3];
// GLOBAL: SIM1 0x22025e58
double g_airField33F4;
// GLOBAL: SIM1 0x22024b00
double g_airField3404;
// GLOBAL: SIM1 0x220275c8
double g_airField3424;
// GLOBAL: SIM1 0x22025f70
double g_airField342C;
// GLOBAL: SIM1 0x22024ae8
double g_airField34A4;
// GLOBAL: SIM1 0x22025d98
double g_airField34B4;
// GLOBAL: SIM1 0x220267c8
double g_airField34BC;
// GLOBAL: SIM1 0x22024670
double g_airField34C4;
// GLOBAL: SIM1 0x22024338
double g_airField3504;
// GLOBAL: SIM1 0x22026538
double g_airField1400;
// GLOBAL: SIM1 0x22025eb8
double g_airField1408;

// The original table stores a GLOBAL offset or a relocated private address.
struct AirTransfer {
    int shared;
    void* destination;
    unsigned offset;
    unsigned size;
};

// GLOBAL: SIM1 0x2201e3e8
AirTransfer g_airTransfers[] = {
    { 1, (void*)offsetof(GLOBAL, ac_category), 0x0000, 4 },
    { 1, (void*)offsetof(GLOBAL, crash_model_available), 0x0004, 4 },
    { 1, (void*)offsetof(GLOBAL, eyepoint), 0x0014, 6 },
    { 1, (void*)offsetof(GLOBAL, static_cg_to_ground), 0x001c, 4 },
    { 0, &g_initialPitchUnits, 0x0020, 4 },
    { 1, (void*)offsetof(GLOBAL, fuel_tanks.center.capacity), 0x0028, 4 },
    { 1, (void*)offsetof(GLOBAL, fuel_tanks.left_main.capacity), 0x0030, 4 },
    { 1, (void*)offsetof(GLOBAL, fuel_tanks.left_aux.capacity), 0x0038, 4 },
    { 1, (void*)offsetof(GLOBAL, fuel_tanks.left_tip.capacity), 0x0040, 4 },
    { 1, (void*)offsetof(GLOBAL, fuel_tanks.right_main.capacity), 0x0048, 4 },
    { 1, (void*)offsetof(GLOBAL, fuel_tanks.right_aux.capacity), 0x0050, 4 },
    { 1, (void*)offsetof(GLOBAL, fuel_tanks.right_tip.capacity), 0x0058, 4 },
    { 1, (void*)offsetof(GLOBAL, fuel_tanks.center2.capacity), 0x0060, 4 },
    { 1, (void*)offsetof(GLOBAL, fuel_tanks.center3.capacity), 0x0068, 4 },
    { 1, (void*)offsetof(GLOBAL, fuel_tanks.external1.capacity), 0x0070, 4 },
    { 1, (void*)offsetof(GLOBAL, fuel_tanks.external2.capacity), 0x0078, 4 },
    { 1, (void*)offsetof(GLOBAL, engine_type), 0x028c, 1 },
    { 1, (void*)offsetof(GLOBAL, number_of_engines), 0x028e, 2 },
    { 1, (void*)offsetof(GLOBAL, fuel_wgt_per_gal), 0x0290, 2 },
    { 1, (void*)offsetof(GLOBAL, throttle_lower_limit), 0x0292, 2 },
    { 1, (void*)offsetof(GLOBAL, land_me_available), 0x0294, 4 },
    { 1, (void*)offsetof(GLOBAL, aircraft_flaps_available), 0x02a8, 4 },
    { 1, (void*)offsetof(GLOBAL, aircraft_stall_horn_available), 0x02ac, 4 },
    { 1, (void*)offsetof(GLOBAL, smoke_system_available), 0x02b0, 4 },
    { 1, (void*)offsetof(GLOBAL, aircraft_engine_mixture_available), 0x02b4, 4 },
    { 1, (void*)offsetof(GLOBAL, aircraft_carb_heat_available), 0x02b8, 4 },
    { 1, (void*)offsetof(GLOBAL, aircraft_pitot_heat_available), 0x02bc, 4 },
    { 1, (void*)offsetof(GLOBAL, aircraft_spoiler_available), 0x02c0, 4 },
    { 0, &g_autoSpoilers, 0x02c4, 4 },
    { 1, (void*)offsetof(GLOBAL, aircraft_is_tail_dragger), 0x0304, 4 },
    { 1, (void*)offsetof(GLOBAL, aircraft_strobes_available), 0x0308, 4 },
    { 1, (void*)offsetof(GLOBAL, aircraft_toe_brakes_available), 0x030c, 4 },
    { 1, (void*)offsetof(GLOBAL, aircraft_vor2_gauge_available), 0x0328, 4 },
    { 1, (void*)offsetof(GLOBAL, aircraft_prop_type_available), 0x0338, 4 },
    { 0, &g_autoBrakes, 0x0310, 4 },
    { 1, (void*)offsetof(GLOBAL, aircraft_autopilot_available), 0x0298, 4 },
    { 1, (void*)offsetof(GLOBAL, aircraft_vs_hold_available), 0x029c, 4 },
    { 0, &g_defaultVerticalSpeed, 0x02a0, 4 },
    { 0, &g_flareEnabled, 0x02a4, 4 },
    { 0, &g_spoilerons, 0x02c8, 4 },
    { 0, &g_spoilerFlapThreshold, 0x02cc, 8 },
    { 0, &g_spoilerDeadband, 0x02d4, 8 },
    { 0, &g_spoilerGain, 0x02dc, 8 },
    { 0, &g_gearWarningEnabled, 0x02e4, 4 },
    { 0, &g_gearWarningThrottle, 0x02e8, 4 },
    { 0, &g_gearWarningFlap, 0x02ec, 8 },
    { 0, &g_gearWarningMinFlap, 0x02f4, 8 },
    { 0, &g_reportStall, 0x02fc, 4 },
    { 0, &g_airField0300, 0x0300, 4 },
    { 1, (void*)offsetof(GLOBAL, auto_throttle_aspd_available), 0x0314, 4 },
    { 1, (void*)offsetof(GLOBAL, auto_throttle_mach_available), 0x0318, 4 },
    { 1, (void*)offsetof(GLOBAL, auto_throttle_rpm_available), 0x031c, 4 },
    { 1, (void*)offsetof(GLOBAL, aircraft_nav1_obs_available), 0x0320, 4 },
    { 1, (void*)offsetof(GLOBAL, aircraft_nav2_obs_available), 0x0324, 4 },
    { 1, (void*)offsetof(GLOBAL, aircraft_nav1_available), 0x032c, 4 },
    { 1, (void*)offsetof(GLOBAL, aircraft_nav2_available), 0x0330, 4 },
    { 1, (void*)offsetof(GLOBAL, aircraft_markers_available), 0x0334, 4 },
    { 0, &g_pitchByElevator, 0x0340, 116 },
    { 0, &g_rollByAileron, 0x03b4, 116 },
    { 0, &g_airField0428, 0x0428, 116 },
    { 0, &g_groundEffect, 0x049c, 180 },
    { 0, &g_liftByMach, 0x0550, 276 },
    { 0, &g_liftByAlpha, 0x0664, 756 },
    { 0, &g_rollBetaByAlpha, 0x0b58, 148 },
    { 0, &g_rollRateByAlpha, 0x0c74, 148 },
    { 0, &g_yawBetaByAlpha, 0x0d2c, 148 },
    { 0, &g_yawRateByAlpha, 0x0e28, 148 },
    { 0, &g_pitchByAlpha, 0x0ee0, 756 },
    { 0, &g_machLiftElevator, 0x0958, 34 },
    { 0, &g_machLiftAlphaRate, 0x097a, 34 },
    { 0, &g_machLiftPitchRate, 0x099c, 34 },
    { 0, &g_machLiftIncidence, 0x09be, 34 },
    { 0, &g_machPitchElevator, 0x09e0, 34 },
    { 0, &g_machPitchAlphaRate, 0x0a02, 34 },
    { 0, &g_machPitchRate, 0x0a24, 34 },
    { 0, &g_machPitchIncidence, 0x0a46, 34 },
    { 0, &g_machBaseDrag, 0x0a68, 34 },
    { 0, &g_machPitchBias, 0x0a8a, 34 },
    { 0, &g_machSideBeta, 0x0aac, 34 },
    { 0, &g_machSideRudder, 0x0ace, 34 },
    { 0, &g_machSideHeadingRate, 0x0af0, 34 },
    { 0, &g_machSideBankRate, 0x0b12, 34 },
    { 0, &g_machRollBeta, 0x0b34, 34 },
    { 0, &g_machRollRudder, 0x0bec, 34 },
    { 0, &g_machRollAileron, 0x0c0e, 34 },
    { 0, &g_machRollHeadingRate, 0x0c30, 34 },
    { 0, &g_machRollBankRate, 0x0c52, 34 },
    { 0, &g_machYawBeta, 0x0d08, 34 },
    { 0, &g_machYawRudder, 0x0dc0, 34 },
    { 0, &g_machYawAileron, 0x0de2, 34 },
    { 0, &g_machYawHeadingRate, 0x0e04, 34 },
    { 0, &g_machYawBankRate, 0x0ebc, 34 },
    { 0, &g_legacyMixtureCurve, 0x2f80, 34 },
    { 0, &g_legacyTorqueGrid, 0x2fa2, 162 },
    { 0, &g_legacyThrustGrid, 0x3044, 162 },
    { 0, &g_n1ByFlow, 0x3298, 34 },
    { 0, &g_airByN1, 0x32ba, 34 },
    { 0, &g_eprByN1, 0x32dc, 34 },
    { 0, &g_n2ByN1, 0x32fe, 34 },
    { 0, &g_pressureByN2, 0x3320, 34 },
    { 0, &g_temperatureByEpr, 0x3342, 34 },
    { 0, &g_legacyOilPressureGain, 0x11d4, 2 },
    { 0, &g_legacyOilHeatGain, 0x11d6, 2 },
    { 0, &g_legacyOilPressureOffset, 0x11d8, 2 },
    { 0, &g_legacyOilHeatOffset, 0x11da, 2 },
    { 0, &g_legacyBladeScale, 0x11de, 2 },
    { 0, &g_legacyFixedBlade, 0x11e0, 2 },
    { 0, &g_rpmRange, 0x11e2, 2 },
    { 0, &g_baseRpm, 0x11e8, 2 },
    { 0, &g_legacyHighBlade, 0x11e4, 2 },
    { 0, &g_legacyLowBlade, 0x11e6, 2 },
    { 0, &g_legacySingleMagPower, 0x11ea, 2 },
    { 0, &g_legacyMixtureScale, 0x11f0, 2 },
    { 0, &g_ratedHorsepower, 0x11f2, 2 },
    { 0, &g_legacyMixtureLimit, 0x11f4, 2 },
    { 0, &g_legacyPropellerDiameter, 0x11f6, 2 },
    { 0, &g_legacyEgtScale, 0x1200, 2 },
    { 0, &g_airField1202, 0x1202, 2 },
    { 0, &g_legacyIdlePower, 0x1204, 2 },
    { 0, &g_legacyPowerRange, 0x1206, 2 },
    { 0, &g_rpmScale, 0x120c, 2 },
    { 0, &g_legacyCarbHeatPower, 0x120e, 2 },
    { 0, &g_legacyPressureRpmScale, 0x1212, 2 },
    { 0, &g_legacyPowerHeatScale, 0x1214, 2 },
    { 0, &g_legacyPropellerInertia, 0x11f8, 8 },
    { 0, &g_useLocalEngines, 0x1218, 4 },
    { 0, &g_cylinderDisplacement, 0x121c, 8 },
    { 0, &g_compressionRatio, 0x1224, 8 },
    { 0, &g_cylinderCount, 0x122c, 4 },
    { 0, &g_ratedRpm, 0x1230, 8 },
    { 0, &g_powerReference, 0x1238, 8 },
    { 0, &g_loadSensitiveFuel, 0x1240, 4 },
    { 0, &g_coolingType, 0x1244, 4 },
    { 0, &g_starterGain, 0x1248, 8 },
    { 0, &g_supercharged, 0x1250, 4 },
    { 0, &g_maxManifoldPressure, 0x1254, 8 },
    { 0, &g_minManifoldPressure, 0x125c, 8 },
    { 0, &g_boostRatio, 0x1264, 8 },
    { 0, &g_airField126C, 0x126c, 8 },
    { 0, &g_boostType, 0x1274, 4 },
    { 0, &g_extraBoost, 0x1278, 8 },
    { 0, &g_extraPressure, 0x1280, 8 },
    { 0, &g_autoStartMixture, 0x1288, 4 },
    { 0, &g_forceIgnition, 0x128c, 4 },
    { 0, &g_propellerEnabled, 0x1290, 4 },
    { 0, &g_airField1294, 0x1294, 4 },
    { 0, &g_propellerDiameter, 0x1298, 8 },
    { 0, &g_propellerInertia, 0x12a0, 8 },
    { 0, &g_maxPitch, 0x12a8, 8 },
    { 0, &g_minPitch, 0x12b0, 8 },
    { 0, &g_minGovernedRpm, 0x12b8, 8 },
    { 0, &g_governorGain, 0x12c0, 8 },
    { 0, &g_propellerRatio, 0x12c8, 8 },
    { 0, &g_fixedPitch, 0x12d0, 8 },
    { 0, &g_staticBlendSpeed, 0x12d8, 8 },
    { 0, &g_throttlePressure, 0x23f0, 36 },
    { 0, &g_combustionEfficiency, 0x2414, 68 },
    { 0, &g_torqueEfficiency, 0x2458, 84 },
    { 0, &g_engineFriction, 0x24ac, 68 },
    { 0, &g_efficiencyGrid, 0x24f0, 1352 },
    { 0, &g_powerGrid, 0x2a38, 1352 },
    { 0, &g_modelCode, 0x30e6, 1 },
    { 0, &g_airField30E7, 0x30e7, 1 },
    { 0, &g_referenceSpeedKnots, 0x30e8, 2 },
    { 0, &g_maxIndicatedSpeed, 0x30ea, 4 },
    { 0, &g_airspeedBias, 0x30ee, 2 },
    { 0, &g_airspeedScale, 0x30f0, 2 },
    { 0, &g_flapSeconds, 0x30f2, 8 },
    { 0, &g_spoilerSeconds, 0x30fa, 8 },
    { 0, &g_emptyWeight, 0x3102, 4 },
    { 0, &g_stallAngleUnits, 0x3106, 2 },
    { 0, &g_airField3108, 0x3108, 4 },
    { 0, &g_brakeStrength, 0x310c, 2 },
    { 0, &g_cleanLoadLimit, 0x310e, 2 },
    { 0, &g_negativeLoadLimit, 0x3110, 2 },
    { 0, &g_flapLoadLimit, 0x3112, 2 },
    { 0, &g_flapNegativeLoadLimit, 0x3114, 2 },
    { 0, &g_rawBaseDrag, 0x3116, 2 },
    { 0, &g_rawFlapDrag, 0x3118, 2 },
    { 0, &g_rawGearDrag, 0x311a, 2 },
    { 0, &g_rawSpoilerDrag, 0x311c, 2 },
    { 0, &g_airField311E, 0x311e, 8 },
    { 0, &g_airField3126, 0x3126, 8 },
    { 0, &g_airField312E, 0x312e, 8 },
    { 0, &g_rawZeroLiftUnits, 0x3136, 2 },
    { 0, &g_rawLiftAlphaRate, 0x3138, 4 },
    { 0, &g_rawLiftPitchRate, 0x313c, 4 },
    { 0, &g_rawLiftElevator, 0x3140, 2 },
    { 0, &g_rawLiftIncidence, 0x3142, 2 },
    { 0, &g_flapLiftCoefficient, 0x3144, 8 },
    { 0, &g_liftSpoiler, 0x314c, 8 },
    { 0, &g_rawRollBeta, 0x3154, 2 },
    { 0, &g_rawRollAileron, 0x3156, 2 },
    { 0, &g_rawRollRudder, 0x3158, 4 },
    { 0, &g_rawRollBankRate, 0x315c, 4 },
    { 0, &g_rawRollHeadingRate, 0x3160, 4 },
    { 0, &g_rollSpoiler, 0x3164, 8 },
    { 0, &g_rawPitchBias, 0x316c, 4 },
    { 0, &g_rawPitchAlphaRate, 0x3170, 4 },
    { 0, &g_rawPitchElevator, 0x3174, 4 },
    { 0, &g_rawPitchIncidence, 0x3178, 4 },
    { 0, &g_rawPitchRate, 0x317c, 4 },
    { 0, &g_pitchTailControl, 0x3180, 8 },
    { 0, &g_pitchTailRate, 0x3188, 8 },
    { 0, &g_rawPitchTrim, 0x3190, 8 },
    { 0, &g_pitchFlap, 0x3198, 8 },
    { 0, &g_pitchGear, 0x31a0, 8 },
    { 0, &g_pitchSpoiler, 0x31a8, 8 },
    { 0, &g_rawYawBeta, 0x31b0, 4 },
    { 0, &g_rawYawAileron, 0x31b4, 2 },
    { 0, &g_rawYawRudder, 0x31b6, 4 },
    { 0, &g_yawTailControl, 0x31ba, 8 },
    { 0, &g_yawTailRate, 0x31c2, 8 },
    { 0, &g_rawYawBankRate, 0x31ca, 4 },
    { 0, &g_rawYawHeadingRate, 0x31ce, 2 },
    { 0, &g_rawYawAsymmetry, 0x31d0, 4 },
    { 0, &g_rawSideBeta, 0x31d4, 2 },
    { 0, &g_rawSideRudder, 0x31d6, 2 },
    { 0, &g_rawSideBankRate, 0x31d8, 4 },
    { 0, &g_rawSideHeadingRate, 0x31dc, 4 },
    { 0, &g_wingArea, 0x16f0, 4 },
    { 0, &g_spanInches, 0x16f4, 2 },
    { 0, &g_chordInches, 0x16f6, 2 },
    { 0, &g_airField16F8, 0x16f8, 2 },
    { 0, &g_incidenceUnits, 0x16fa, 2 },
    { 0, &g_wingTwistUnits, 0x16fc, 2 },
    { 0, &g_rawDragFactor, 0x1700, 4 },
    { 0, &g_airField1704, 0x1704, 2 },
    { 0, &g_rawDragMode, 0x1706, 2 },
    { 0, &g_airField1708, 0x1708, 2 },
    { 0, &g_airField170A, 0x170a, 2 },
    { 0, &g_airField170C, 0x170c, 2 },
    { 0, &g_airField170E, 0x170e, 2 },
    { 0, &g_liftOffsetUnits, 0x1710, 2 },
    { 0, &g_airField1712, 0x1712, 2 },
    { 0, &g_airField1714, 0x1714, 2 },
    { 0, &g_lateralArmInches, 0x1716, 2 },
    { 0, &g_airField1718, 0x1718, 2 },
    { 1, (void*)offsetof(GLOBAL, mach_max_operate), 0x31e0, 4 },
    { 0, &g_elevatorForceScale, 0x31e4, 8 },
    { 0, &g_aileronForceScale, 0x31ec, 8 },
    { 0, &g_airField31F4, 0x31f4, 8 },
    { 0, &g_positiveElevatorTravel, 0x31fc, 8 },
    { 0, &g_negativeElevatorTravel, 0x3204, 8 },
    { 0, &g_negativeAileronTravel, 0x320c, 8 },
    { 0, &g_positiveAileronTravel, 0x3214, 8 },
    { 0, &g_rudderTravel, 0x321c, 8 },
    { 0, &g_trimTravel, 0x3224, 8 },
    { 0, &g_rawTrimEnabled, 0x322c, 4 },
    { 0, &g_alphaForceFactor, 0x3230, 8 },
    { 0, &g_elevatorForceFactor, 0x3238, 8 },
    { 0, &g_trimForceFactor, 0x3240, 8 },
    { 0, &g_pitchForceGain, 0x3248, 8 },
    { 0, &g_aileronForceFactor, 0x3250, 8 },
    { 0, &g_rollForceGain, 0x3258, 8 },
    { 0, &g_fullFlap, 0x3260, 8 },
    { 0, &g_fullSpoiler, 0x3268, 8 },
    { 0, &g_bankController, 0x174c, 80 },
    { 0, &g_headingController, 0x179c, 80 },
    { 0, &g_verticalController, 0x17ec, 80 },
    { 0, &g_pitchController, 0x183c, 80 },
    { 0, &g_courseController, 0x188c, 80 },
    { 0, &g_beamController, 0x18dc, 80 },
    { 0, &g_glideController, 0x192c, 80 },
    { 0, &g_pitchRateController, 0x197c, 80 },
    { 0, &g_yawDamper, 0x19cc, 80 },
    { 0, &g_landingYaw, 0x1a1c, 80 },
    { 0, &g_landingBank, 0x1a6c, 80 },
    { 0, &g_rollRateController, 0x1abc, 80 },
    { 0, &g_speedController, 0x1b0c, 80 },
    { 0, &g_airController, 0x1b5c, 80 },
    { 0, &g_rpmController, 0x1bac, 80 },
    { 0, &g_highSpeedBankLimit, 0x3270, 8 },
    { 0, &g_lowSpeedBankLimit, 0x3278, 8 },
    { 0, &g_bankHighSpeed, 0x3280, 8 },
    { 0, &g_bankLowSpeed, 0x3288, 8 },
    { 0, &g_maxCommandPitch, 0x3290, 2 },
    { 0, &g_minCommandPitch, 0x3292, 2 },
    { 0, &g_bankTrimFactor, 0x3294, 4 },
    { 0, &g_turbineOilPressureGain, 0x171a, 2 },
    { 0, &g_oilHeatGain, 0x171c, 2 },
    { 0, &g_turbineOilPressureOffset, 0x171e, 2 },
    { 0, &g_oilHeatOffset, 0x1720, 2 },
    { 0, &g_coreFraction, 0x1722, 2 },
    { 0, &g_fuelResponse, 0x1724, 2 },
    { 0, &g_n1Response, 0x1726, 2 },
    { 0, &g_n2Response, 0x1728, 2 },
    { 0, &g_n1Scale, 0x172a, 2 },
    { 0, &g_turbineLimit, 0x172c, 2 },
    { 0, &g_temperatureScale, 0x172e, 2 },
    { 0, &g_pressureScale, 0x1730, 4 },
    { 0, &g_starterDrive, 0x1734, 2 },
    { 0, &g_starterCutoff, 0x1736, 2 },
    { 0, &g_idleCommand, 0x1738, 2 },
    { 0, &g_throttleRange, 0x173a, 2 },
    { 0, &g_flameoutAltitude, 0x173c, 4 },
    { 0, &g_ratedThrust, 0x1740, 4 },
    { 0, &g_egtScale, 0x1744, 2 },
    { 0, &g_flowScale, 0x1746, 2 },
    { 0, &g_reverseThrottleScale, 0x1748, 4 },
    { 0, &g_emptyBankInertia, 0x3364, 4 },
    { 0, &g_emptyPitchInertia, 0x3368, 4 },
    { 0, &g_emptyHeadingInertia, 0x336c, 4 },
    { 0, &g_emptyProductInertia, 0x3370, 4 },
    { 0, &g_legacyCenterPosition, 0x3374, 12 },
    { 0, &g_legacyMainPosition, 0x3380, 12 },
    { 0, &g_legacyAuxPosition, 0x338c, 12 },
    { 0, &g_legacyTipPosition, 0x3398, 12 },
    { 1, (void*)offsetof(GLOBAL, gear_type), 0x1bfc, 4 },
    { 0, &g_steeringEnabled, 0x1c00, 4 },
    { 0, &g_centerWheel, 0x1c04, 188 },
    { 0, &g_leftWheel, 0x1cc0, 188 },
    { 0, &g_rightWheel, 0x1d7c, 188 },
    { 0, &g_contact2, 0x1e38, 188 },
    { 0, &g_contact6, 0x1ef4, 188 },
    { 0, &g_contact7, 0x1fb0, 188 },
    { 0, &g_contact10, 0x206c, 188 },
    { 0, &g_propellerContact, 0x2128, 188 },
    { 0, &g_contact8, 0x21e4, 188 },
    { 0, &g_contact9, 0x22a0, 188 },
    { 0, &g_centerGearSeconds, 0x235c, 8 },
    { 0, &g_leftGearSeconds, 0x2364, 8 },
    { 0, &g_rightGearSeconds, 0x236c, 8 },
    { 1, (void*)offsetof(GLOBAL, eng1.x_pos), 0x2378, 2 },
    { 1, (void*)offsetof(GLOBAL, eng1.y_pos), 0x237a, 2 },
    { 1, (void*)offsetof(GLOBAL, eng1.z_pos), 0x237c, 2 },
    { 1, (void*)offsetof(GLOBAL, eng2.x_pos), 0x237e, 2 },
    { 1, (void*)offsetof(GLOBAL, eng2.y_pos), 0x2380, 2 },
    { 1, (void*)offsetof(GLOBAL, eng2.z_pos), 0x2382, 2 },
    { 1, (void*)offsetof(GLOBAL, eng3.x_pos), 0x2384, 2 },
    { 1, (void*)offsetof(GLOBAL, eng3.y_pos), 0x2386, 2 },
    { 1, (void*)offsetof(GLOBAL, eng3.z_pos), 0x2388, 2 },
    { 1, (void*)offsetof(GLOBAL, eng4.x_pos), 0x238a, 2 },
    { 1, (void*)offsetof(GLOBAL, eng4.y_pos), 0x238c, 2 },
    { 1, (void*)offsetof(GLOBAL, eng4.z_pos), 0x238e, 2 },
    { 0, &g_engine1.thrustArm, 0x2390, 8 },
    { 0, &g_engine1.verticalArm, 0x2398, 8 },
    { 0, &g_engine1.longitudinalArm, 0x23a0, 8 },
    { 0, &g_engine2.thrustArm, 0x23a8, 8 },
    { 0, &g_engine2.verticalArm, 0x23b0, 8 },
    { 0, &g_engine2.longitudinalArm, 0x23b8, 8 },
    { 0, &g_engine3.thrustArm, 0x23c0, 8 },
    { 0, &g_engine3.verticalArm, 0x23c8, 8 },
    { 0, &g_engine3.longitudinalArm, 0x23d0, 8 },
    { 0, &g_engine4.thrustArm, 0x23d8, 8 },
    { 0, &g_engine4.verticalArm, 0x23e0, 8 },
    { 0, &g_engine4.longitudinalArm, 0x23e8, 8 },
    { 0, &g_finArea, 0x33a4, 8 },
    { 0, &g_finAspectRatio, 0x33ac, 8 },
    { 0, &g_rotorIncidence, 0x33b4, 8 },
    { 0, &g_finArm, 0x33bc, 8 },
    { 0, &g_finHeight, 0x33c4, 8 },
    { 0, &g_finLiftBias, 0x33cc, 8 },
    { 0, &g_rotorProfileDrag, 0x33d4, 8 },
    { 0, &g_finEfficiency, 0x33dc, 8 },
    { 0, &g_stabilizerArea, 0x33e4, 8 },
    { 0, &g_stabilizerAspectRatio, 0x33ec, 8 },
    { 0, &g_airField33F4, 0x33f4, 8 },
    { 0, &g_stabilizerArm, 0x33fc, 8 },
    { 0, &g_airField3404, 0x3404, 8 },
    { 0, &g_stabilizerLiftBias, 0x340c, 8 },
    { 0, &g_stabilizerDragBias, 0x3414, 8 },
    { 0, &g_stabilizerEffectiveness, 0x341c, 8 },
    { 0, &g_airField3424, 0x3424, 8 },
    { 0, &g_airField342C, 0x342c, 8 },
    { 0, &g_rotorHeight, 0x3434, 8 },
    { 0, &g_rotorRollTrim, 0x343c, 8 },
    { 0, &g_rotorPitchTrim, 0x3444, 8 },
    { 0, &g_rotorRadius, 0x344c, 8 },
    { 0, &g_mainBladeFactor, 0x3454, 8 },
    { 0, &g_mainThrustScale, 0x345c, 8 },
    { 0, &g_mainBladeInertia, 0x3464, 8 },
    { 0, &g_mainBladeChord, 0x346c, 8 },
    { 0, &g_mainLiftBias, 0x3474, 8 },
    { 0, &g_mainProfileDrag, 0x347c, 8 },
    { 0, &g_mainSolidity, 0x3484, 8 },
    { 0, &g_rotorReferenceArea, 0x348c, 8 },
    { 0, &g_mainAspectRatio, 0x3494, 8 },
    { 0, &g_nominalRotorRate, 0x349c, 8 },
    { 0, &g_airField34A4, 0x34a4, 8 },
    { 0, &g_tailRotorArm, 0x34ac, 8 },
    { 0, &g_airField34B4, 0x34b4, 8 },
    { 0, &g_airField34BC, 0x34bc, 8 },
    { 0, &g_airField34C4, 0x34c4, 8 },
    { 0, &g_tailRadius, 0x34cc, 8 },
    { 0, &g_tailBladeFactor, 0x34d4, 8 },
    { 0, &g_tailThrustScale, 0x34dc, 8 },
    { 0, &g_tailBladeInertia, 0x34e4, 8 },
    { 0, &g_tailBladeChord, 0x34ec, 8 },
    { 0, &g_tailLiftSlope, 0x34f4, 8 },
    { 0, &g_tailProfileDrag, 0x34fc, 8 },
    { 0, &g_airField3504, 0x3504, 8 },
    { 0, &g_fuselageFrontArea, 0x350c, 8 },
    { 0, &g_fuselageSideDrag, 0x3514, 8 },
    { 0, &g_fuselageAlphaDrag, 0x351c, 8 },
    { 0, &g_fuselageDragBias, 0x3524, 8 },
    { 0, &g_fuselageSideArea, 0x352c, 8 },
    { 0, &g_fuselageVerticalArea, 0x3534, 8 },
    { 0, &g_actuatorParameters, 0x12e0, 36 },
    { 0, &g_outputByRpm, 0x1304, 84 },
    { 0, &g_airField1400, 0x1400, 8 },
    { 0, &g_airField1408, 0x1408, 8 },
    { 0, &g_rollTrim, 0x1410, 8 },
    { 0, &g_yawTrimScale, 0x1418, 8 },
    { 0, &g_elevatorByPressure, 0x1420, 84 },
    { 0, &g_aileronByPressure, 0x1474, 84 },
    { 0, &g_rudderByPressure, 0x14c8, 84 },
    { 0, &g_rollControlScale, 0x151c, 84 },
    { 0, &g_thrustParameters, 0x16c0, 16 },
    { 0, &g_gyroPitchScale, 0x16d0, 8 },
    { 0, &g_gyroYawScale, 0x16d8, 8 },
    { 0, &g_asymmetricThrustArm, 0x16e0, 8 },
    { 0, &g_gearDrive, 0x16e8, 4 },
    { 0, &g_flapDrive, 0x16ec, 4 },
    { 0, &g_leftMain, 0x007c, 48 },
    { 0, &g_rightMain, 0x00ac, 48 },
    { 0, &g_leftAux, 0x00dc, 48 },
    { 0, &g_rightAux, 0x010c, 48 },
    { 0, &g_leftTip, 0x013c, 48 },
    { 0, &g_rightTip, 0x016c, 48 },
    { 0, &g_center, 0x019c, 48 },
    { 0, &g_center2, 0x01cc, 48 },
    { 0, &g_center3, 0x01fc, 48 },
    { 0, &g_external1, 0x022c, 48 },
    { 0, &g_external2, 0x025c, 48 },
    { 0, &g_pitchControlByAlpha, 0x1570, 84 },
    { 0, &g_pitchIncidenceByAlpha, 0x15c4, 84 },
    { 0, &g_pitchAlphaRateByAlpha, 0x1618, 84 },
    { 0, &g_pitchRateByAlpha, 0x166c, 84 },
    { 0, &g_exhaustParameters, 0x1358, 24 },
    { 0, &g_headParameters, 0x1370, 32 },
    { 0, &g_coolantParameters, 0x1390, 32 },
    { 0, &g_oilParameters, 0x13b0, 32 },
    { 0, &g_oilPressureParameters, 0x13d0, 24 },
    { 0, &g_fuelPressureParameters, 0x13e8, 24 },
};

typedef char CheckTransfers[sizeof(g_airTransfers) == 435 * 16 ? 1 : -1];

// Original: SIM1.sim 0x220103b0
// FUNCTION: SIM1 0x220103b0
void ApplyAirTransfers(AirFile* data)
{
    for (unsigned i = 0; i < sizeof(g_airTransfers) / sizeof(g_airTransfers[0]); ++i) {
        AirTransfer* entry = &g_airTransfers[i];
        unsigned base = 0;
        if (entry->shared)
            base = (unsigned)ImportTable.global;
        ((FS6API*)ImportTable.api.linkage)->memory_copy(
            (char*)entry->destination + base, (char*)data + entry->offset, entry->size);
    }
}
