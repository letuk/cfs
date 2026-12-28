#ifndef SIM1_UNITS_H
#define SIM1_UNITS_H

// Keep the shared conversion factors in retail data order (0x2201d820
// onward). VC5 uses declaration order when scheduling x87 operands.
extern double g_angleUnitsPerRadian, g_radiansPerAngleUnit;
extern double g_radiansPerDegree, g_degreesPerRadian;
extern double g_inverse65535, g_inverse32767, g_inverse16384;
extern double g_inverse256, g_inverse128, g_percentScale;
extern double g_scale65535, g_scale32767, g_scale256;
extern double g_positionToFeet, g_feetToPosition, g_feetToMeters;
extern double g_inchesToFeet, g_secondsToHours;

#endif
