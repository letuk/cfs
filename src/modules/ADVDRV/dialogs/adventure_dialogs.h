#ifndef ADVDRV_ADVENTURE_DIALOGS_H
#define ADVDRV_ADVENTURE_DIALOGS_H

#include "module/services.h"

int ListAdventures(FILETYPE type, unsigned* count, FoundFlight** adventures); // 0x20615bf0
int SelectAdventure(void); // 0x20615c40
int SelectAdventureAtStart(void); // 0x20615c50
int SelectLesson(void); // 0x20615c60

#endif
