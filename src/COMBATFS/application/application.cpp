#include "application.h"
#include <afxdisp.h>
#include "application_startup.h"
#include "application_loop.h"
#include "application_shutdown.h"
#include "platform/arithmetic_exceptions.h"
#include "memory/memory.h"

// Native VC5 CRT entry shared with the empty retail call at 0x004098c0.
// The original source-level name of that lifecycle call is not established.
extern "C" int __cdecl _setargv();

// The constructor and message map precede the compiler-generated app
// initializer in retail. LINK orders the public entries within this group.
#pragma code_seg(".early$b")
// Original: COMBATFS.EXE 0x00401060
// FUNCTION: COMBATFS 0x00401060
CombatFsApp::CombatFsApp()
    : CWinApp(NULL)
{
}

#pragma code_seg()

// Original: COMBATFS.EXE 0x004010f0
// FUNCTION: COMBATFS 0x004010f0
int CombatFsApp::ExitInstance()
{
    RunWithArithmeticRecovery(ShutdownApplicationRuntime);
    TerminateMemory();
    return CWinApp::ExitInstance();
}

// Original: COMBATFS.EXE 0x00401110
// FUNCTION: COMBATFS 0x00401110
BOOL CombatFsApp::InitInstance()
{
    _setargv();
    InitializeMemory();
    AfxEnableControlContainer();
    return RunWithArithmeticRecovery(InitializeApplicationRuntime);
}

// Original: COMBATFS.EXE 0x00401130
// FUNCTION: COMBATFS 0x00401130
int CombatFsApp::Run()
{
    RunWithArithmeticRecovery(RunApplicationLoop);
    return ExitInstance();
}

// Original: COMBATFS.EXE 0x00401040 (_GetBaseMessageMap)
// Original: COMBATFS.EXE 0x00401050 (GetMessageMap)
// GLOBAL: COMBATFS 0x00419000
// CombatFsApp::messageMap

// GLOBAL: COMBATFS 0x00419008
// CombatFsApp::_messageEntries

#pragma code_seg(".early$b")
BEGIN_MESSAGE_MAP(CombatFsApp, CWinApp)
END_MESSAGE_MAP()

// Original: COMBATFS.EXE 0x0041c7a8 (application object)
// CRT initializer 0x004010b0 calls construction at 0x004010c0 and registers
// destruction via 0x004010d0. The atexit callback is at 0x004010e0.
// GLOBAL: COMBATFS 0x0041c7a8
CombatFsApp g_app;

// Compiler-generated members and initializers of the application object.
// VC5 /Ob1 emits the implicit destructor out of line and inlines
// CObject::operator delete in the scalar deleting destructor.
// SYNTHETIC: COMBATFS 0x004010a0
// CombatFsApp::~CombatFsApp

// SYNTHETIC: COMBATFS 0x00401080
// CombatFsApp::`scalar deleting destructor'

// SYNTHETIC: COMBATFS 0x00401040
// CombatFsApp::_GetBaseMessageMap

// SYNTHETIC: COMBATFS 0x00401050
// CombatFsApp::GetMessageMap

// SYNTHETIC: COMBATFS 0x004010b0
// $E127

// SYNTHETIC: COMBATFS 0x004010c0
// $E124

// SYNTHETIC: COMBATFS 0x004010d0
// $E126

// SYNTHETIC: COMBATFS 0x004010e0
// $E125
