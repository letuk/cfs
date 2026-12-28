#ifndef FS6_TYPES_H
#define FS6_TYPES_H

#include <windows.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// Original shared C ABI, FrontUI.pdb type 0x1530, field list 0x152f.
typedef struct DATETIME DATETIME;
struct DATETIME
{
    USHORT year;
    USHORT month;
    USHORT day;
    USHORT hour;
    USHORT minute;
    USHORT second;
};

typedef char VerifyDateTime[
    sizeof(DATETIME) == 12 && offsetof(DATETIME, year) == 0 &&
    offsetof(DATETIME, month) == 2 && offsetof(DATETIME, day) == 4 &&
    offsetof(DATETIME, hour) == 6 && offsetof(DATETIME, minute) == 8 &&
    offsetof(DATETIME, second) == 10 ? 1 : -1];

#ifdef __cplusplus
}
#endif

#endif
