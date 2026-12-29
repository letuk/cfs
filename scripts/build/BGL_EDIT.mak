TARGET=BGL_EDIT
IMAGE=BGL_EDIT.DLL
SOURCE=..\..\src\modules\BGL_EDIT
COMMON_UNITS=shared_state
COMMON_ORDER=..\..\scripts\build\BGL_EDIT.common
LINK_OPT=/opt:ref
VCROOT=..\..\tools\vc5\DEVSTUDIO\VC
# LINK uses the CRT's qsort to order imports. Pin it for this linker only.
LINKER=linker\LINK.EXE
LINK_DEPS=$(LINKER) linker\MSVCRT.DLL linker\LINK.EXE.local
LDFLAGS=/dll /entry:DllMain@12 /base:0x206a0000
LIBS=bgl_edit.res kernel32.lib user32.lib comdlg32.lib msvcrt.lib
LIB_DEPS=bgl_edit.res
# Second link without the debug directory for byte comparisons.
MATCH_DIR=..\tests\$(TARGET)

# Objects follow the retail address order.
OBJECTS= \
    entry.obj \
    linkage.obj \
    layout_tool.obj \
    layout_dialogs.obj \
    scenery_source.obj \
    object_groups.obj \
    object_templates.obj

!include ..\..\scripts\build\common.mak
!include ..\..\scripts\build\linker.mak

RES_DIR=$(SOURCE)\resources
bgl_edit.res: $(RES_DIR)\bgl_edit.rc $(BUILD)\BGL_EDIT.mak
    rc /c65001 /i$(SOURCE) /fo$@ $(RES_DIR)\bgl_edit.rc
