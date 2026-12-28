#ifndef MAIN_MENU_STATE_H
#define MAIN_MENU_STATE_H

#ifdef __cplusplus
extern "C" {
#endif

void HandleMenuNotification(unsigned notification, unsigned data); // 0x2093aaf0
void HandleControlCommand(unsigned command, unsigned data); // 0x2093ab00
void UpdateMenuState(void); // 0x2093ab20

#ifdef __cplusplus
}
#endif

#endif
