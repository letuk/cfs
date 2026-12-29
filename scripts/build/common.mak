# Invoked from build\<target>. Private includes are scoped to this module.
BUILD=..\..\scripts\build
CFLAGS=/nologo /W3 /Gz /O2 /Ob1 /MD /Z7 $(MODULE_FLAGS) /I..\..\include /I$(SOURCE) /c
AFLAGS=/nologo /c /coff /Cx /Zd /W2 /I$(SOURCE) /I..\..\include
!IFNDEF LINK_OPT
LINK_OPT=/opt:noref
!ENDIF
!IFNDEF LINKER
LINKER=link
!ENDIF
LINKFLAGS=/nologo /machine:i386 /subsystem:windows,4.0 /incremental:no $(LINK_OPT)

!IFDEF MATCH_DIR
all: $(IMAGE) $(MATCH_DIR)\$(IMAGE)
!ELSE
all: $(IMAGE)
!ENDIF

!include dependencies.mak

$(IMAGE): $(OBJECTS) $(COMMON_OBJECTS) $(COMMON_ORDER) $(ORDER_FILE) $(IMPORTS) $(LIB_DEPS) $(LINK_DEPS)
    $(LINKER) $(LINKFLAGS) /debug $(LDFLAGS) /pdb:$(TARGET).pdb /map:$(TARGET).map /out:$(IMAGE) @<<
$(OBJECTS)
$(COMMON_OBJECTS)
$(LIBS)
<<

# The debug directory precedes the read-only data in VC5 images. Link
# the same objects without it for literal comparisons against retail.
!IFDEF MATCH_DIR
!IF !EXIST($(MATCH_DIR)\$(TARGET).map)
$(MATCH_DIR)\$(IMAGE): force_map
force_map:
!ENDIF
$(MATCH_DIR)\$(IMAGE): $(IMAGE)
    if not exist $(MATCH_DIR) mkdir $(MATCH_DIR)
    $(LINKER) $(LINKFLAGS) $(LDFLAGS) /map:$(MATCH_DIR)\$(TARGET).map /out:$@ @<<
$(OBJECTS)
$(COMMON_OBJECTS)
$(LIBS)
<<
!ENDIF
