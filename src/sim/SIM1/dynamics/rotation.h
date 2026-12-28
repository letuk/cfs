#ifndef SIM1_ROTATION_H
#define SIM1_ROTATION_H

extern double g_rotation[3][3];
void TransformVector(double* x, double* y, double* z, const double matrix[3][3]);

#endif
