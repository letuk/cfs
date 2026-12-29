#ifndef LANDING_STATE_H
#define LANDING_STATE_H

extern long g_groundAltitude; // 0x20694340, at the end of the landing in 1/65536 m, without the bits above 256 m
extern unsigned g_landingDistance; // 0x20694344, between the first and the last sample

#endif
