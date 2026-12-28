#ifndef SIM1_CONTROLS_H
#define SIM1_CONTROLS_H

struct ControlInput {
    int mode;
    short value, weight;
};

extern ControlInput g_elevatorInputs[6], g_aileronInputs[6], g_rudderInputs[6];
short MixControlInputs(const ControlInput* input);
void UpdateControls();
void UpdateControlForces();

extern double g_inverse16384, g_scale16383, g_actuatorLimit;
double MoveActuator(double position, double target, double seconds, double factor, double travel);
void UpdateActuatorSupply();
void UpdateSpoilers();
void UpdateFlaps();
void UpdateLandingGear();
void UpdateAutoBrakes();

#endif
