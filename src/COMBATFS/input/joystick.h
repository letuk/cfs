#ifndef COMBATFS_JOYSTICK_H
#define COMBATFS_JOYSTICK_H

#include <windows.h>
#include <mmsystem.h>
#include <fs6/fs6api.h>

#ifdef __cplusplus
extern "C" {
#endif

// 0x198-byte device record: one-based winmm joystick ID and its capabilities.
typedef struct JoystickDevice JoystickDevice;
struct JoystickDevice
{
    UINT device;
    JOYCAPSA caps;
};
typedef char VerifyJoystickDevice[sizeof(JoystickDevice) == 0x198 ? 1 : -1];

extern JoystickDevice g_joysticks[16];
extern ULONG g_joystickCount;
extern BOOL g_joysticksEnumerated;
extern BOOL g_joystickPovCentered;
extern BOOL g_joystickProbeIncremental;
extern UINT g_joystickProbeLimit;
extern char g_joystickButtonLabel[56];
extern char g_joystickAxisLabel[52];
extern BOOL g_joystickLabelsLoaded;
extern ULONG g_joystickButtonLabelLength;
extern ULONG g_joystickAxisLabelLength;

// FS6API joystick providers; names are inferred.
ULONG CountJoysticks();
ULONG GetJoystickData(JOYID id, JOYDATA* data);
LONG ReadJoystickCapabilities(JOYID id, JOYCAPSA* caps, char* oemName);
ULONG GetJoystickType(JOYID id, JOYTYPE* type);
void SenseJoystick(JOYID id, JOYSENSE sense, JOYCODE* code);
void JoystickCodeToString(JOYCODE code, char* text, ULONG capacity);
void JoystickStringToCode(char* text, JOYCODE* code);

#ifdef __cplusplus
}
#endif

#endif
