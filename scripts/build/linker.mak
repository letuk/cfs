# Copy of LINK with the CRT from the VC5 CD, whose qsort orders the imports.
# The target sets LINKER to linker\LINK.EXE and adds the files to LINK_DEPS.
$(LINKER): $(VCROOT)\BIN\LINK.EXE
    if not exist linker mkdir linker
    copy /y $** $@

linker\MSVCRT.DLL: $(VCROOT)\REDIST\MSVCRT.DLL
    if not exist linker mkdir linker
    copy /y $** $@

linker\LINK.EXE.local: $(LINKER)
    type nul > $@
