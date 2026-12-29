#ifndef CHAIN_EVENT_CHAIN_H
#define CHAIN_EVENT_CHAIN_H

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*EventHandler)(unsigned value, unsigned data);
typedef void (*ContextEventHandler)(unsigned value, unsigned data, unsigned context, unsigned contextData);

enum {
    CHAIN_NOTIFICATION = 20, // Value is a notification such as NOTIFY_SHUTDOWN.
    CHAIN_COUNT = 37
};

#define NOTIFY_SHUTDOWN 0x37

void ModuleInit(void); // 0x206d1020
void ModuleDeinit(void); // 0x206d1040

int AddEventHandler(unsigned chain, EventHandler handler); // 0x206d1070
int AddContextEventHandler(unsigned chain, ContextEventHandler handler, unsigned context, unsigned contextData); // 0x206d1090
int RemoveContextEventHandler(unsigned chain, ContextEventHandler handler, unsigned context, unsigned contextData); // 0x206d10c0
int RemoveEventHandler(unsigned chain, EventHandler handler); // 0x206d11e0
void PostEvent(unsigned chain, unsigned value, unsigned data); // 0x206d12e0

#ifdef __cplusplus
}
#endif

#endif
