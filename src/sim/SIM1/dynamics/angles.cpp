// GLOBAL: SIM1 0x2201d940
double g_two = 2.0;

// Original: SIM1.sim 0x22008680
// FUNCTION: SIM1 0x22008680
double AddAngles(double angle, double delta)
{
    const double pi = 3.14159265359;
    double sum = angle + delta;

    // Retail corrects at most one revolution and preserves both endpoints.
    if (sum > pi)
        sum -= g_two * pi;
    if (sum < -pi)
        sum -= g_two * -pi;
    return sum;
}
