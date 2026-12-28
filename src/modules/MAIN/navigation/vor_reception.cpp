#include "navigation.h"

// Decides whether the signal is lost between two range limits. Each limit is a
// line over the height: (height - startHeight) * slope + base, slope in Q16.
// Below the near limit the signal is always received. From there to the far limit
// the probability of a loss rises.
//
// Original: MAIN.DLL 0x2094544a
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x2094544a
void TestReception(int nearHeight, int nearSlope, int nearBase, int farHeight, int farSlope, int farBase,
                   int distance, int height, unsigned char* received)
{
    *received = 1;
    int nearLimit = (int)((__int64)(height - nearHeight) * nearSlope >> 16) + nearBase;
    if (nearLimit >= distance)
        return;
    int farLimit = (int)((__int64)(height - farHeight) * farSlope >> 16) + farBase;
    unsigned step = (unsigned)(farLimit - nearLimit) >> 8;
    if (step == 0)
        return;

    // 0 at the far limit, 256 at the near limit. Beyond the far limit the unsigned
    // division wraps and only the low word of the quotient counts.
    unsigned short strength = (unsigned short)((unsigned)(farLimit - distance) / step);
    unsigned short random = (unsigned short)ImportTable.utilities.link->random();
    short noise = (short)((random >> 8) - (strength >> 4));
    if (noise >= 0 && noise > (short)strength)
        *received = 0;
}

// Clears the signal strength when the aircraft leaves the service volume of the
// station. The volume depends on the published range in nautical miles.
//
// Original: MAIN.DLL 0x209454f7
// Retail is hand-written assembly.
// FUNCTION: MAIN 0x209454f7
void CheckVorReception(int distance, VOR_INFO_STRUCTURE* station, int height)
{
    unsigned char received;

    if (height <= 244) {
        if (distance <= 5556)
            return;
        TestReception(0, 0x155c80c, 0, 0, 0x25f9c8b, 0, distance, height, &received);
    } else if (station->range == 0) {
        return;
    } else if (station->range <= 25) {
        // For the two smaller classes retail compares the address of the station
        // instead of the distance with the minimum range. The early exit is never
        // taken, but the near limit in TestReception accepts the same distances.
        if (height <= 2896) {
            if ((int)station <= 46300)
                return;
            TestReception(244, 0xa20e7, 46300, 152, 0xd8134, 46300, distance, height, &received);
        } else {
            TestReception(2896, -0x309df, 74080, 2896, -0x1833f, 83340, distance, height, &received);
        }
    } else if (station->range < 50) {
        if (height <= 3810) {
            if ((int)station <= 74080)
                return;
            TestReception(244, 0x6fbea, 74080, 152, 0xca921, 74080, distance, height, &received);
        } else {
            TestReception(3810, -0x1833f, 101877, 3810, -0x1833f, 120310, distance, height, &received);
        }
    } else if (height <= 4420) {
        if (distance <= 83340)
            return;
        TestReception(244, 0x27ea84, 83340, 152, 0x293b14, 92600, distance, height, &received);
    } else if (height <= 9601) {
        if (distance <= 185200)
            return;
        TestReception(4420, 0x725fc, 250020, 4420, 0xe4bf8, 259280, distance, height, &received);
    } else {
        if (distance <= 185200)
            return;
        TestReception(9601, -0x66758, 287060, 9601, -0xaa8eb, 333360, distance, height, &received);
    }
    if (!received)
        station->signal_strength = 0;
}
