#ifndef SIM1_ENGINE_FIXED_H
#define SIM1_ENGINE_FIXED_H

// Reconstruction helpers for signed word saturation and unsigned
// double-width products in the register-based engine routines.
inline int SaturateWord(int value)
{
    if (value > 32767) return 32767;
    if (value < -32768) return -32767;
    return value;
}

inline unsigned Product(unsigned a, unsigned b, int shift)
{
    return (unsigned)(((unsigned __int64)a * b) >> shift);
}

#endif
