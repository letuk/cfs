#include <math.h>
#include "module/state.h"
#include "motion.h"
#include "rotation.h"

extern double g_inverse65535, g_scale65535;
// GLOBAL: SIM1 0x2201d820
double g_angleUnitsPerRadian = 10430.37835;
// GLOBAL: SIM1 0x2201d828
double g_radiansPerAngleUnit = 9.587379924e-05;
// GLOBAL: SIM1 0x2201d8e0
double g_feetToMeters = 0.3048;
// GLOBAL: SIM1 0x22021808
double g_pitch;
// GLOBAL: SIM1 0x22021810
double g_bank;
// GLOBAL: SIM1 0x22021818
double g_heading;
// GLOBAL: SIM1 0x22021820
unsigned g_rawPitch;
// GLOBAL: SIM1 0x22021824
unsigned g_rawBank;
// GLOBAL: SIM1 0x22021828
unsigned g_rawHeading;
// GLOBAL: SIM1 0x22021830
double g_cosPitch;
// GLOBAL: SIM1 0x22021838
double g_sinPitch;
// GLOBAL: SIM1 0x22021840
double g_cosBank;
// GLOBAL: SIM1 0x22021848
double g_sinBank;
// GLOBAL: SIM1 0x22021850
double g_cosHeading;
// GLOBAL: SIM1 0x22021858
double g_sinHeading;
// GLOBAL: SIM1 0x220212c8
double g_qw;
// GLOBAL: SIM1 0x220212d0
double g_qx;
// GLOBAL: SIM1 0x220212d8
double g_qy;
// GLOBAL: SIM1 0x220212e0
double g_qz;
// GLOBAL: SIM1 0x220212e8
double g_previousDw;
// GLOBAL: SIM1 0x220212f0
double g_previousDx;
// GLOBAL: SIM1 0x220212f8
double g_previousDy;
// GLOBAL: SIM1 0x22021300
double g_previousDz;
// GLOBAL: SIM1 0x22021690
double g_previousWorldX;
// GLOBAL: SIM1 0x22021698
double g_previousWorldY;
// GLOBAL: SIM1 0x220216a0
double g_previousWorldZ;
// GLOBAL: SIM1 0x220230d0
double g_horizontalSpeed;

// GLOBAL: SIM1 0x22023420
double g_rotation[3][3];

// Original: SIM1.sim 0x22004a30
// FUNCTION: SIM1 0x22004a30
void UpdateAngleFunctions()
{
    g_sinPitch = sin(g_pitch);
    g_cosPitch = cos(g_pitch);
    g_sinBank = sin(g_bank);
    g_cosBank = cos(g_bank);
    g_sinHeading = sin(g_heading);
    g_cosHeading = cos(g_heading);
}

// Original: SIM1.sim 0x22004a90
// FUNCTION: SIM1 0x22004a90
void UpdateRotationMatrix()
{
    const double ww = g_qw * g_qw, xx = g_qx * g_qx;
    const double yy = g_qy * g_qy, zz = g_qz * g_qz;
    g_rotation[0][0] = ww + xx - yy - zz;
    g_rotation[1][0] = 2.0 * (g_qy * g_qx + g_qz * g_qw);
    g_rotation[2][0] = 2.0 * (g_qz * g_qx - g_qy * g_qw);
    g_rotation[0][1] = 2.0 * (g_qy * g_qx - g_qz * g_qw);
    g_rotation[1][1] = ww - xx + yy - zz;
    g_rotation[2][1] = 2.0 * (g_qz * g_qy + g_qx * g_qw);
    g_rotation[0][2] = 2.0 * (g_qy * g_qw + g_qz * g_qx);
    g_rotation[1][2] = 2.0 * (g_qz * g_qy - g_qx * g_qw);
    g_rotation[2][2] = ww - xx - yy + zz;
}

// Original: SIM1.sim 0x22004c30
// FUNCTION: SIM1 0x22004c30
void TransformVector(double* x, double* y, double* z, const double matrix[3][3])
{
    double a = *x, c = *z, b = *y;
    *x = matrix[1][0] * b + matrix[0][0] * a + matrix[2][0] * c;
    *y = matrix[0][1] * a + matrix[1][1] * b + matrix[2][1] * c;
    *z = matrix[0][2] * a + matrix[1][2] * b + matrix[2][2] * c;
}

// Original: SIM1.sim 0x22004860
// FUNCTION: SIM1 0x22004860
void ReadAttitude()
{
    g_pitch = ImportTable.state->attitude[0] * (g_inverse65535 * g_radiansPerAngleUnit);
    g_bank = ImportTable.state->attitude[1] * (g_inverse65535 * g_radiansPerAngleUnit);
    g_heading = ImportTable.state->attitude[2] * (g_inverse65535 * g_radiansPerAngleUnit);
    g_rawPitch = ImportTable.state->attitude[0];
    g_rawBank = ImportTable.state->attitude[1];
    g_rawHeading = ImportTable.state->attitude[2];

    double sp = sin(g_pitch * 0.5), cp = cos(g_pitch * 0.5);
    double sb = sin(g_bank * 0.5), cb = cos(g_bank * 0.5);
    double sh = sin(g_heading * 0.5), ch = cos(g_heading * 0.5);
    g_qw = ch * (cp * cb) + sh * (sp * sb);
    g_qx = ch * (cp * sb) - sh * (sp * cb);
    g_qy = ch * (sp * cb) + sh * (cp * sb);
    g_qz = sh * (cp * cb) - ch * (sp * sb);
    UpdateAngleFunctions();
    UpdateRotationMatrix();
}

// Original: SIM1.sim 0x22015510
// FUNCTION: SIM1 0x22015510
void SetAttitude(unsigned pitch, unsigned bank, unsigned heading)
{
    ImportTable.state->attitude[0] = pitch;
    ImportTable.state->attitude[1] = bank;
    ImportTable.state->attitude[2] = heading;
    g_rawPitch = ImportTable.state->attitude[0];
    g_rawBank = ImportTable.state->attitude[1];
    g_rawHeading = ImportTable.state->attitude[2];
    g_pitch = ImportTable.state->attitude[0] * (g_inverse65535 * g_radiansPerAngleUnit);
    g_bank = ImportTable.state->attitude[1] * (g_inverse65535 * g_radiansPerAngleUnit);
    g_heading = ImportTable.state->attitude[2] * (g_inverse65535 * g_radiansPerAngleUnit);
    ReadAttitude();
}

// Original: SIM1.sim 0x22004160
// FUNCTION: SIM1 0x22004160
void IntegrateAttitude()
{
    // Quaternion axes follow bank, pitch, heading. Body velocity components
    // enter the same frame in Z, X, Y order.
    double dw = -(g_qx * g_bodyBankRate + g_qy * g_bodyPitchRate + g_qz * g_bodyHeadingRate) * g_half;
    double dx = (g_qw * g_bodyBankRate + g_qy * g_bodyHeadingRate - g_qz * g_bodyPitchRate) * g_half;
    double dy = (g_qw * g_bodyPitchRate + g_qz * g_bodyBankRate - g_qx * g_bodyHeadingRate) * g_half;
    double dz = (g_qw * g_bodyHeadingRate + g_qx * g_bodyPitchRate - g_qy * g_bodyBankRate) * g_half;
    g_qw += (g_previousDw + dw) * g_stepSeconds * g_half;
    g_qx += (g_previousDx + dx) * g_stepSeconds * g_half;
    g_qy += (g_previousDy + dy) * g_stepSeconds * g_half;
    g_qz += (g_previousDz + dz) * g_stepSeconds * g_half;
    g_previousDw = dw;
    g_previousDx = dx;
    g_previousDy = dy;
    g_previousDz = dz;

    double inverseNorm = 1.0 / sqrt(g_qw*g_qw + g_qx*g_qx + g_qy*g_qy + g_qz*g_qz);
    g_qw *= inverseNorm;
    g_qx *= inverseNorm;
    g_qy *= inverseNorm;
    g_qz *= inverseNorm;

    double ww = g_qw*g_qw, xx = g_qx*g_qx, yy = g_qy*g_qy, zz = g_qz*g_qz;
    double forward = ww + xx - yy - zz;
    double lateral = g_two * (g_qy*g_qx + g_qz*g_qw);
    double vertical = g_two * (g_qz*g_qx - g_qy*g_qw);
    double rightUp = g_two * (g_qz*g_qy + g_qx*g_qw);
    double up = ww - xx - yy + zz;
    g_previousWorldX = g_worldX;
    g_previousWorldY = g_worldY;
    g_previousWorldZ = g_worldZ;
    g_worldZ = forward * g_bodyZ + g_two * (g_qy*g_qx - g_qz*g_qw) * g_bodyX
             + g_two * (g_qy*g_qw + g_qz*g_qx) * g_bodyY;
    g_worldX = lateral * g_bodyZ + (ww - xx + yy - zz) * g_bodyX
             + g_two * (g_qz*g_qy - g_qx*g_qw) * g_bodyY;
    g_worldY = vertical * g_bodyZ + rightUp * g_bodyX + up * g_bodyY;
    g_horizontalSpeed = sqrt(g_worldZ*g_worldZ + g_worldX*g_worldX);
    ImportTable.state->groundSpeed = long(g_horizontalSpeed * g_feetToMeters * g_scale65535);

    if (vertical <= -1.0)
        g_pitch = g_half * 3.14159265359;
    else if (vertical >= 1.0)
        g_pitch = g_half * -3.14159265359;
    else
        g_pitch = asin(-vertical);

    double cp = cos(g_pitch);
    double ch = forward / cp;
    if (ch > 1.0) ch = 1.0;
    if (ch < -1.0) ch = -1.0;
    double cb = up / cp;
    if (cb > 1.0) cb = 1.0;
    if (cb < -1.0) cb = -1.0;
    if (forward == 0.0)
        g_heading = 0.0;
    else
        g_heading = lateral < 0.0 ? -acos(ch) : acos(ch);
    if (up == 0.0)
        g_bank = 0.0;
    else
        g_bank = rightUp < 0.0 ? -acos(cb) : acos(cb);

    g_rawPitch = long(g_pitch * g_scale65535 * g_angleUnitsPerRadian);
    g_rawBank = long(g_bank * g_scale65535 * g_angleUnitsPerRadian);
    g_rawHeading = long(g_heading * g_scale65535 * g_angleUnitsPerRadian);
    ImportTable.state->attitude[0] = g_rawPitch;
    ImportTable.state->attitude[1] = long(g_bank * g_scale65535 * g_angleUnitsPerRadian);
    ImportTable.state->attitude[2] = long(g_heading * g_scale65535 * g_angleUnitsPerRadian);
    UpdateAngleFunctions();
    UpdateRotationMatrix();
}
