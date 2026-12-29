#ifndef ADVDRV_PROGRESS_H
#define ADVDRV_PROGRESS_H

extern int g_progressDisabled;

extern unsigned g_progressSeconds; // Remaining time of the message

void ShowProgress(int loading); // 0x20617dd0
void HideProgress(void); // 0x20617e40

#endif
