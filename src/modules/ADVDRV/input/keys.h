#ifndef ADVDRV_KEYS_H
#define ADVDRV_KEYS_H

// A key is its virtual key code with the modifiers of KEYBOARDKEY in bits 8 to 10.
#define MAX_KEY 0x7ff
#define KEY_COUNT 0x800

extern char g_enabledKeys[KEY_COUNT];

void InitializeKeys(void); // 0x206156a0
void ReleaseKeys(void); // 0x206156c0
void EnableKey(unsigned key); // 0x206156f0
void DisableKey(unsigned key); // 0x20615790
void HandleCommand(unsigned command, int* handled); // 0x20615800

#endif
