#ifndef MAIN_EVENTS_H
#define MAIN_EVENTS_H

// Event chains of CHAIN.DLL. RunFrame posts the periodic ones. Their rates follow
// the GLOBAL::do_chain_* counters that UpdateFrameTiming advances.
typedef enum EventChain {
    CHAIN_FRAME = 1,
    CHAIN_18_HZ = 2,
    CHAIN_1_HZ = 3,
    CHAIN_4_SECONDS = 4,
    CHAIN_6_HZ = 5,
    CHAIN_8_SECONDS = 6,
    CHAIN_DIALOG_FRAME = 9,
    CHAIN_COMMAND = 11, // unhandled menu commands, data is a CommandMessage
    CHAIN_PAUSED_FRAME = 13,
    CHAIN_NOTIFICATION = 20 // value is a Notification
} EventChain;

// Values posted on CHAIN_NOTIFICATION. HandleCommand and StartMain are the
// senders, which gives the names.
typedef enum Notification {
    NOTIFY_FLIGHT_LOAD = 0x25, // data is the file
    NOTIFY_FLIGHT_SAVE = 0x26, // data is the file
    NOTIFY_CLOCK_SET = 0x33,
    NOTIFY_STARTUP = 0x36,
    NOTIFY_SHUTDOWN = 0x37,
    NOTIFY_PAUSED = 0x38,
    NOTIFY_RESUMED = 0x39,
    NOTIFY_APPLICATION_RESTART = 0x3a,
    NOTIFY_MENU_MODE_START = 0x40,
    NOTIFY_MENU_MODE_STOP = 0x41,
    NOTIFY_CONTEXT_MENU_MODE_START = 0x42,
    NOTIFY_CONTEXT_MENU_MODE_STOP = 0x43,
    NOTIFY_DIALOG_MODE_START = 0x44,
    NOTIFY_DIALOG_MODE_STOP = 0x45,
    NOTIFY_MEMORY_LOW = 0x46,
    NOTIFY_END_FLIGHT = 0x80
} Notification;

#endif
