TARGET=COMBATFS
IMAGE=COMBATFS.EXE
SOURCE=..\..\src\COMBATFS
COMMON_UNITS=palette_cache application_storage window_state
COMMON_ORDER=..\..\scripts\build\COMBATFS.common
ORDER_FILE=..\..\scripts\build\COMBATFS.order
# VC5 resolves imports in library and external reference order.
IMPORTS=..\..\scripts\build\COMBATFS.imports.rsp
# Merge the MFC startup groups ahead of the ordered application code.
LDFLAGS=/merge:.early=.text /base:0x400000 /entry:WinMainCRTStartup /include:_atexit /order:@$(ORDER_FILE) @$(IMPORTS)
# Retail shares identical MFC and service stubs. Order all aliases together.
LINK_OPT=/opt:ref,icf
VCROOT=..\..\tools\vc5\DEVSTUDIO\VC
# LINK uses the CRT's qsort to order imports. Pin it for this linker only.
LINKER=linker\LINK.EXE
SYSTEM_IMPORTS=kernel32_imports.lib user32_imports.lib gdi32_imports.lib
LINK_DEPS=$(LINKER) linker\MSVCRT.DLL linker\LINK.EXE.local ddraw_imports.lib $(SYSTEM_IMPORTS)
DXGUID=..\..\tools\dx6\lib\dxguid.lib
# Resolve strcmpi and strupr through the VC5 aliases before CRT startup.
LIB_DEPS=directx_guids.obj $(VCROOT)\LIB\OLDNAMES.LIB runtime.lib combatfs_resources.obj
# The DirectX identifier block precedes the CRT exception scope table.
LIBS=$(SYSTEM_IMPORTS) advapi32.lib shell32.lib winmm.lib imm32.lib ddraw_imports.lib msacm32.lib mfcs42.lib mfc42.lib $(LIB_DEPS) comctl32.lib uuid.lib /nodefaultlib:msvcrt.lib
MATCH_DIR=..\tests\$(TARGET)

MODULE_FLAGS=/GX /DSTRICT /D_AFXDLL

# Public functions follow verified entry VA order. Object order also controls
# static initializers and contributions to the data sections.
OBJECTS= \
    application.obj \
    application_shutdown.obj \
    application_message_storage.obj \
    application_timer.obj \
    application_help.obj \
    application_platform.obj \
    application_loop.obj \
    window_mode.obj \
    installation_media.obj \
    application_startup.obj \
    application_movie.obj \
    window_placement.obj \
    application_launch.obj \
    module_imports.obj \
    window_classes.obj \
    application_state.obj \
    palette_tables.obj \
    application_language.obj \
    fullscreen_colors.obj \
    main_window.obj \
    events.obj \
    floating_window.obj \
    app_window_registry.obj \
    app_window_procedure.obj \
    app_window_backing.obj \
    window_regions.obj \
    window_notifications.obj \
    module_discovery.obj \
    modules.obj \
    application_errors.obj \
    builtin_api.obj \
    riff_reader.obj \
    wave_data.obj \
    application_callbacks.obj \
    application_services.obj \
    application_control.obj \
    application_busy.obj \
    application_profile.obj \
    private_profile.obj \
    command_line.obj \
    dialog_registry.obj \
    module_api.obj \
    dialog_messages.obj \
    file_types.obj \
    paths.obj \
    path_split.obj \
    file_search.obj \
    path_validation.obj \
    file_names.obj \
    file_errors.obj \
    files_abort.obj \
    files_mapping.obj \
    images.obj \
    palette_conversion.obj \
    joystick.obj \
    keyboard_state.obj \
    memory.obj \
    palette_state.obj \
    memory_reallocation.obj \
    menus.obj \
    mouse_sense.obj \
    resources.obj \
    strings.obj \
    sound.obj \
    record_array.obj \
    app_window_drawing.obj \
    graphics_frames.obj \
    app_window_lifetime.obj \
    app_window_text.obj \
    arithmetic_exceptions.obj \
    hardware_options.obj \
    graphics_release.obj \
    graphics_surfaces.obj \
    graphics_initialization.obj \
    directplay_storage.obj \
    directplay.obj \
    display_settings.obj \
    graphics_adapters.obj \
    graphics_capabilities.obj \
    graphics_window_surface.obj \
    graphics_surface_lock.obj \
    graphics_rectangles.obj \
    cursor_bitmap_creation.obj \
    cursor_bitmap.obj \
    cursor_bitmap_render.obj \
    cursor_bitmap_composite.obj \
    cursor_bitmap_tracking.obj \
    indexed_blits.obj \
    app_window_overlays.obj \
    graphics_clipping.obj \
    graphics_overlay.obj \
    hardware_cursor.obj \
    app_window_palette.obj \
    app_window_composite.obj \
    hardware_selection.obj \
    hardware_settings.obj \
    application_fonts.obj \
    app_window_layout.obj \
    files.obj \
    mouse_yoke.obj \
    dialog_window.obj \
    app_window_input.obj

!include ..\..\scripts\build\common.mak

$(LINKER): $(VCROOT)\BIN\LINK.EXE
    if not exist linker mkdir linker
    copy /y $** $@

linker\MSVCRT.DLL: $(VCROOT)\REDIST\MSVCRT.DLL
    if not exist linker mkdir linker
    copy /y $** $@

linker\LINK.EXE.local: $(LINKER)
    type nul > $@

# Keep the VC5 thunk sort and the verified hint/name order independent.
NAME_ORDER=$(BUILD)\COMBATFS.names.toml
IMPORT_DEPS=$(BUILD)\import_library.py $(BUILD)\..\analysis\coff.py $(NAME_ORDER) $(IMPORTS)
IMPORT_TOOL=..\..\.venv\Scripts\python.exe $(BUILD)\import_library.py
kernel32_imports.lib: $(VCROOT)\LIB\KERNEL32.LIB $(IMPORT_DEPS)
    $(IMPORT_TOOL) $(VCROOT)\LIB\KERNEL32.LIB $(NAME_ORDER) $(IMPORTS) $@

user32_imports.lib: $(VCROOT)\LIB\USER32.LIB $(IMPORT_DEPS)
    $(IMPORT_TOOL) $(VCROOT)\LIB\USER32.LIB $(NAME_ORDER) $(IMPORTS) $@

gdi32_imports.lib: $(VCROOT)\LIB\GDI32.LIB $(IMPORT_DEPS)
    $(IMPORT_TOOL) $(VCROOT)\LIB\GDI32.LIB $(NAME_ORDER) $(IMPORTS) $@

# Use the older export order with the VC5 stdcall symbols. LIB reads only
# the archive for decoration (LNK4001). No DirectDraw DLL is linked or run.
DDRAW_DEF=$(SOURCE)\platform\ddraw.def
ddraw_imports.lib: $(DDRAW_DEF) $(VCROOT)\LIB\DDRAW.LIB $(BUILD)\COMBATFS.mak
    lib /nologo /machine:i386 /def:$(DDRAW_DEF) /out:$@ $(VCROOT)\LIB\DDRAW.LIB

RES_DIR=$(SOURCE)\resources
# The images and the trailer come from the local retail image and are not part of the sources.
RETAIL=..\..\original\Combat Flight Simulator\COMBATFS.EXE
combatfs.res: $(RES_DIR)\combatfs.rc "$(RETAIL)" $(BUILD)\extract_resources.py $(BUILD)\COMBATFS.mak
    ..\..\.venv\Scripts\python.exe $(BUILD)\extract_resources.py "$(RETAIL)" resources --resource icon 101 combatfs.ico --resource cursor 102 hand.cur --resource cursor 103 increase.cur --resource cursor 104 decrease.cur --trailer 6 1 combatfs.bin
    rc /c65001 /i $(RES_DIR) /i resources /fo$@ $(RES_DIR)\combatfs.rc

# The German string block 1 carries a separate trailer before its PAD suffix.
combatfs_resources.obj: combatfs.res $(BUILD)\resource_object.py $(BUILD)\COMBATFS.mak
    ..\..\.venv\Scripts\python.exe $(BUILD)\resource_object.py combatfs.res $@ --version 4 --codepage 1252 --trailer 6 1 1031 resources\combatfs.bin --file-alignment 512 --padding PADDINGXXPADDING

# The retail GUID table predates the July SDK. Keep the SDK archive intact.
GUID_LAYOUT=$(SOURCE)\platform\directx_guids.toml
directx_guids.c: $(DXGUID) $(GUID_LAYOUT) $(BUILD)\guid_table.py $(BUILD)\..\analysis\coff.py
    ..\..\.venv\Scripts\python.exe $(BUILD)\guid_table.py $(DXGUID) $(GUID_LAYOUT) $@

directx_guids.obj: directx_guids.c $(BUILD)\COMBATFS.mak $(BUILD)\common.mak $(BUILD)\environment.cmd
    cl $(CFLAGS) /Fo$@ directx_guids.c

# VC5 LINK folds GetFileDiskType with the CRT handler only when both
# objects carry debug information. Keep the CRT's cdecl ABI and archive
# placement so __defaultmatherr follows the other CRT data.
runtime_base.lib: $(VCROOT)\LIB\MSVCRT.LIB $(VCROOT)\CRT\SRC\MERR.C $(BUILD)\COMBATFS.mak
    cl /nologo /O2 /Ob1 /MD /Z7 /c /Fomerr.obj $(VCROOT)\CRT\SRC\MERR.C
    lib /nologo /out:$@ /remove:build\intel\dll_obj\merr.obj $(VCROOT)\LIB\MSVCRT.LIB merr.obj

runtime.lib: runtime_base.lib $(IMPORT_DEPS)
    $(IMPORT_TOOL) runtime_base.lib $(NAME_ORDER) $(IMPORTS) $@ --dll MSVCRT
