#ifndef FE_IMPORT_THUNKS_H
#define FE_IMPORT_THUNKS_H

// Include first. The hand-written assembler objects of retail declare the KERNEL32
// functions without dllimport and call them through the thunks of the import library
// at 0x2073e3c0 to 0x2073e3d2. The compiled objects use the import table directly.
// The macro is the switch of WINBASE.H for that.
#define _KERNEL32_

// LIBRARY: FE 0x2073e3c0
// _InitializeCriticalSection@4

// LIBRARY: FE 0x2073e3c6
// _DeleteCriticalSection@4

// LIBRARY: FE 0x2073e3cc
// _EnterCriticalSection@4

// LIBRARY: FE 0x2073e3d2
// _LeaveCriticalSection@4

#endif
