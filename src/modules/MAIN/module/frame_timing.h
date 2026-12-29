#ifndef MAIN_FRAME_TIMING_H
#define MAIN_FRAME_TIMING_H

#ifdef __cplusplus
extern "C" {
#endif

void InitializeClock(void); // 0x20942ff0
void HandleClockTick(unsigned event, unsigned data); // 0x20943103
void NormalizeClock(void); // 0x209433b0

extern unsigned short g_seasonStart[];

#ifdef __cplusplus
}
#endif

#endif
