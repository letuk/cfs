#ifndef COMBATFS_APPLICATION_H
#define COMBATFS_APPLICATION_H

#include <afxwin.h>

// Reconstructed class name. MFC supplies the inherited ABI and registration.
// VTABLE: COMBATFS 0x00419020
class CombatFsApp : public CWinApp
{
public:
    CombatFsApp();

    virtual BOOL InitInstance(); // Slot 22, entry 0x00401110.
    virtual int Run();           // Slot 23, entry 0x00401130.
    virtual int ExitInstance();  // Slot 28, entry 0x004010f0.

    DECLARE_MESSAGE_MAP()
};

extern CombatFsApp g_app;

// Native window object that wraps the main window as m_pMainWnd.
extern CWnd g_applicationWindow;

// Inherited MFC release methods from AFX.INL. The slot at 0x0041902c
// points to AssertValid (ret). Serialize and Dump take one reference each
// and share the ret 4 entry in slots 2 and 4 at 0x00419028 and 0x00419030.
// VC5 keeps Dump as the public PDB symbol for both slots.
// LIBRARY: COMBATFS 0x004022b0 symbol
// ?AssertValid@CObject@@UBEXXZ

// LIBRARY: COMBATFS 0x004022c0 symbol
// ?Dump@CObject@@UBEXAAVCDumpContext@@@Z

#endif
