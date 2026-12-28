#ifndef SIM1_EVENTS_H
#define SIM1_EVENTS_H

#include <fs6/fs6link.h>

typedef void (*EventHandler)(unsigned, unsigned);
struct EventServices {
    FS6LINK header;
    int (*add)(unsigned, EventHandler);
    int (*remove)(unsigned, EventHandler);
    void (*post)(unsigned, unsigned, unsigned);
};
typedef char CheckEventServices[offsetof(EventServices, add) == 0x18 &&
                               offsetof(EventServices, remove) == 0x1c &&
                               offsetof(EventServices, post) == 0x20 ? 1 : -1];

void ModuleInit();
void ModuleDeinit();
void HandleEngineEvent(unsigned, unsigned);
void HandleFlightEvent(unsigned, unsigned);
void HandleControlEvent(unsigned, unsigned);
void HandleFrameEvent(unsigned, unsigned);
int RegisterControls();
int UnregisterControls();
void StopAircraft();

#endif
