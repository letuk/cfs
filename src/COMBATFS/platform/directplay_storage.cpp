#include "directplay.h"

// Ordering this object as a unit keeps the four local VC5 helpers together.
// Original: COMBATFS.EXE 0x00415e30 (compiler-generated initializer)
// Original CRT construction/destruction helpers: 0x00415e40 / 0x00415e60.
// Original atexit registration helper: 0x00415e50.
// GLOBAL: COMBATFS 0x0041e648
DirectPlayLibrary g_directPlay;

// Original: COMBATFS.EXE 0x00415e60 (compiler-generated atexit callback)
// SYNTHETIC: COMBATFS 0x00415e60
// $E2
