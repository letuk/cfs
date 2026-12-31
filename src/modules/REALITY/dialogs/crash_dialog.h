#ifndef REALITY_CRASH_DIALOG_H
#define REALITY_CRASH_DIALOG_H

#include "module/imports.h"

// Reason for a call of CrashDialog::graph
typedef enum GraphMessage {
    GRAPH_OPEN = 0,
    GRAPH_DRAW = 1,
    GRAPH_CLOSE = 2
} GraphMessage;

// Types of the dialog services in UTIL.DLL. src/modules/MAIN/module/dialogs.h lists all codes.
struct DialogField {
    int control; // DialogControl, selects the kind of control at the offset.
    int offset; // Position of the control in the dialog block.
    int format; // DialogFormat, type of the variable.
    void* variable;
    int global; // 1: variable is an offset in GLOBAL. UTIL relocates it and clears this member.
};
typedef char CheckDialogField[sizeof(DialogField) == 0x14 ? 1 : -1];

typedef enum DialogControl {
    DIALOG_CHOICE = 1,
    DIALOG_TEXT = 8
} DialogControl;

typedef enum DialogFormat {
    DIALOG_CALLBACK = 0x2001, // The variable is a function (control, dialog, action).
    DIALOG_CHOICE_SHORT = 0x2006,
    DIALOG_NUMBER = 0x1100f
} DialogFormat;

// Third argument of field callbacks
typedef enum DialogFieldAction {
    DIALOG_FIELD_SHOW = 0, // Variables to dialog
    DIALOG_FIELD_STORE = 1, // Dialog to variables
    DIALOG_FIELD_CHECK = 2 // Validation only
} DialogFieldAction;

// Dialog block. The dialog module reads the limits and points, but the use of them there is not reconstructed.
typedef struct CrashDialog {
    int result;
    int (*accept)(void* dialog);
    int (*graph)(GraphMessage message, unsigned index, void* dialog);
    int unitsStatus; // +0xc
    int units;
    char* verticalSpeed; // +0x14
    char* airspeed;
    int timeCount;
    char** timeLabels; // +0x20
    int heightCount;
    char** heightLabels;
    int labelsReady; // +0x2c
    double startTime; // Seconds relative to the crash
    double endTime;
    double minimum; // Meters
    double maximum;
    void* points; // +0x50, array of GraphPoint
    unsigned pointCount;
} CrashDialog;
typedef char CheckCrashDialog[sizeof(CrashDialog) == 0x58 ? 1 : -1];

// Table of the FS6API functions table_create_entry and table_delete_all
typedef struct RecordTable {
    unsigned count;
    int capacity;
    int growth;
    unsigned recordSize;
    int iterationDepth;
    int hasPendingRemovals;
    void* records;
} RecordTable;

typedef struct GraphPoint {
    double time; // Seconds
    double height; // Meters
} GraphPoint;

typedef struct Scale {
    unsigned limit; // Largest difference in altitude in meters
    unsigned step; // Units between two labels
} Scale;

int ShowCrashDialog(void);
int PrepareCrashDialog(void);
int FinishCrashDialog(void);
int AcceptCrashDialog(void* dialog);
void CollectPositions(void);
void SetGraphBounds(void);
int FormatSpeed(void* control, CrashDialog* dialog, DialogFieldAction action);
int UpdateGraph(GraphMessage message, unsigned index, void* dialog);
int OpenGraph(void* dialog);
int DrawGraph(void);
int CloseGraph(void* dialog);
int DrawGrid(void);
int DrawTrack(void);
void SelectScale(void);
void SetLabels(void);
void ProjectPosition(unsigned index, int time, PIXPOINT* point);

#endif
