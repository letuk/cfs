#ifndef ANALYSIS_WINDOW_H
#define ANALYSIS_WINDOW_H

#include <fs6/app_window.h>

// Messages that the dialog module sends to the window inside of a dialog.
typedef enum GraphMessage {
    GRAPH_OPEN = 0,
    GRAPH_DRAW = 1,
    GRAPH_CLOSE = 2
} GraphMessage;

// Window of the graph in the landing and course dialogs. Only one of them is open at a time.
extern AWIND g_graphWindow; // 0x20694280

// The dialogs share these functions.
int CloseGraph(void* dialog); // 0x20691ae0
int AcceptDialog(void* dialog); // 0x20692250
int FinishAnalysis(void); // 0x20691990

#endif
