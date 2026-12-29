TARGET=ANALYSIS
IMAGE=ANALYSIS.DLL
SOURCE=..\..\src\modules\ANALYSIS
COMMON_UNITS=shared_state
COMMON_ORDER=..\..\scripts\build\ANALYSIS.common
LINK_OPT=/opt:ref
VCROOT=..\..\tools\vc5\DEVSTUDIO\VC
# LINK uses the CRT's qsort to order imports. Pin it for this linker only.
LINKER=linker\LINK.EXE
LINK_DEPS=$(LINKER) linker\MSVCRT.DLL linker\LINK.EXE.local
MODULE_FLAGS=/D_KERNEL32_
LDFLAGS=/dll /entry:DllMain@12 /base:0x20690000
LIBS=analysis.res kernel32.lib msvcrt.lib
LIB_DEPS=analysis.res
# Second link without the debug directory for byte comparisons.
MATCH_DIR=..\tests\$(TARGET)

# Objects follow the retail address order. One of them is assembler.
OBJECTS= \
    entry.obj \
    flight_recorder.obj \
    linkage.obj \
    landing_analysis.obj \
    course_analysis.obj \
    analysis_dialog.obj

!include ..\..\scripts\build\common.mak
!include ..\..\scripts\build\linker.mak

RES_DIR=$(SOURCE)\resources
analysis.res: $(RES_DIR)\analysis.rc $(BUILD)\ANALYSIS.mak
    rc /c65001 /fo$@ $(RES_DIR)\analysis.rc
