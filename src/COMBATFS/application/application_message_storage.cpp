#include <afxwin.h>
#include <stddef.h>

// The original message is g_app.m_msgCur at 0x0041c7dc, offset 0x34.
typedef char VerifyApplicationMessageOffset[offsetof(CWinApp, m_msgCur) == 0x34 &&
    offsetof(CWinApp, m_pMainWnd) == 0x20 ? 1 : -1];
typedef char VerifyMfcMessageLayout[sizeof(MSG) == 28 && offsetof(MSG, message) == 4 &&
    offsetof(MSG, wParam) == 8 && offsetof(MSG, lParam) == 12 ? 1 : -1];

// Retail runs this initializer at 0x0041b008, between the MFC library
// initializer and the application constructor at 0x0041b00c. Storage order
// is reversed: g_app precedes the CWnd in the zero-initialized data.
// LINK cannot order local initializer symbols with /ORDER. Group the
// window initializer before the message map at 0x00401040.
#pragma code_seg(".early$a")
#pragma init_seg(".CRT$XCT")

// Native CWnd construction at 0x00401010 and CRT destruction at 0x00401030.
// GLOBAL: COMBATFS 0x0041c870
CWnd g_applicationWindow;

// Compiler-generated initialization and destruction of g_applicationWindow.
// SYNTHETIC: COMBATFS 0x00401000
// $E120

// SYNTHETIC: COMBATFS 0x00401010
// $E117

// SYNTHETIC: COMBATFS 0x00401020
// $E119

// SYNTHETIC: COMBATFS 0x00401030
// $E118
