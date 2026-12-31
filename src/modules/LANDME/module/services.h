#ifndef LANDME_SERVICES_H
#define LANDME_SERVICES_H

#include <fs6/fs6link.h>
#include <fs6/global.h>

// Slots used by LANDME, with signatures from MAIN, CHAIN, FE, UTIL and WINMSG.
typedef struct MainLinkage {
    FS6LINK header;
    void* unused[8];
    void (*computeBearing)(const LATLONALT*, const LATLONALT*, unsigned short*, int*);
} MainLinkage;

typedef void (*EventHandler)(unsigned value, unsigned data);
typedef struct EventLinkage {
    FS6LINK header;
    int (*add)(unsigned chain, EventHandler handler);
    int (*remove)(unsigned chain, EventHandler handler);
} EventLinkage;

typedef struct FacilityLinkage {
    FS6LINK header;
    void* unused18[2];
    int (*nextSceneryRecord)(unsigned short next, void** record, int* size);
    void* unused24[13];
    void (*setSearchBounds)(const LATLONALT* position, int radius, BOUNDBOX* bounds);
} FacilityLinkage;

typedef struct UtilityLinkage {
    FS6LINK header;
    void* unused18[5];
    void (*sinCos)(unsigned short angle, short* sine, short* cosine);
    void* unused30;
    void (*rotatePoint)(int x, int y, short sine, short cosine, int* rotatedX, int* rotatedY);
    void* unused38;
    int (*vectorAngle)(int x, int y);
    void (*shortMetersToLongitude)(const int* meters, const SIF48* latitude, ANGL48* longitude);
    void* unused44;
    void (*longitudeToMeters)(const ANGL48* longitude, const SIF48* latitude, SIF48* meters);
    void* unused4c;
    void (*convertPosition24)(const void* source, LATLONALT* target);
} UtilityLinkage;

typedef struct MessageLinkage {
    FS6LINK header;
    struct ListNode* (*show)(char* text, int type, unsigned ticks, int append);
} MessageLinkage;

#endif
