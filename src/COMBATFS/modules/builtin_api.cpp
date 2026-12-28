#include "builtin_api.h"
#include "ui/app_window_internal.h"
#include "application/application_busy.h"
#include "application/application_callbacks.h"
#include "application/application_fonts.h"
#include "application/application_profile.h"
#include "application/application_services.h"
#include "application/application_state.h"
#include "application/application_timer.h"
#include "application/command_line.h"
#include "ui/dialog_registry.h"
#include "platform/directplay.h"
#include "application/events.h"
#include "files/file_search.h"
#include "files/file_types.h"
#include "files/files.h"
#include "graphics/hardware_settings.h"
#include "graphics/images.h"
#include "application/installation_media.h"
#include "input/joystick.h"
#include "input/keyboard_state.h"
#include "memory/memory.h"
#include "ui/menus.h"
#include "module_api.h"
#include "modules.h"
#include "input/mouse_sense.h"
#include "input/mouse_yoke.h"
#include "graphics/palette_state.h"
#include "files/paths.h"
#include "application/private_profile.h"
#include "memory/record_array.h"
#include "resources/resources.h"
#include "sound/sound.h"
#include "sound/sound_internal.h"
#include "resources/strings.h"
#include "ui/window_mode.h"

// The application's own service table. Modules receive it through the
// module registry and call every application service through these slots.
// GLOBAL: COMBATFS 0x0041bc80
FS6API g_builtinApi = {
    1, // +0 ModuleID
    NULL, // +4 ModuleInit
    NULL, // +8 ModuleDeinit
    0, // +12 ModuleFlags
    0, // +16 ModulePriority
    NULL, // +20 DialogTable
    OpenApplicationInterface, // +24 application_open
    CloseApplicationInterface, // +28 application_close
    IsApplicationVisible, // +32 application_visible
    CloseApplication, // +36 application_abort
    PostExitCommand, // +40 application_exit
    SuspendApplicationIdle, // +44 application_timer_disable
    ResumeApplicationIdle, // +48 application_timer_enable
    GetApplicationTimer, // +52 application_timer_get
    GetApplicationTime, // +56 application_time_get
    (unsigned long (*)(unsigned long, unsigned long))PostApplicationCommand, // +60 application_event
    (unsigned long (*)(unsigned long, unsigned long))SendApplicationCommand, // +64 application_event_immediate
    GetApplicationDateTime, // +68 application_date_time_get
    SetFullscreenMode, // +72 application_fullscreen_set
    SetDefaultApplicationSize, // +76 application_default_size
    SetApplicationBusy, // +80 application_show_wait
    GetApplicationWindowData, // +84 application_data_get
    GetApplicationGuid, // +88 application_guid_get
    GetInstalledToDirectory, // +92 application_installed_to_dir_get
    GetInstalledFromDirectory, // +96 application_installed_from_dir_get
    OpenAppWindow, // +100 app_window_open
    CloseAppWindow, // +104 app_window_close
    LockAppWindowImage, // +108 app_window_lock
    UnlockAppWindowImage, // +112 app_window_unlock
    OpenAppWindowDialog, // +116 app_window_dialog_open
    CloseAppWindowDialog, // +120 app_window_dialog_close
    SetAppWindow, // +124 app_window_set
    SetAppWindowText, // +128 app_window_set_text
    UpdateAppWindow, // +132 app_window_update
    AddAppWindowRectangle, // +136 app_window_rect_add
    PrintAppWindowText, // +140 app_window_print
    BringAppWindowToFront, // +144 app_window_to_front
    GetAppWindowOrder, // +148 app_window_order_get
    (unsigned long (*)(char*, char*, unsigned long))ReadCommandLineString, // +152 command_line_string_get
    (unsigned long (*)(char*, unsigned long*))ReadCommandLineInteger, // +156 command_line_int_get
    (unsigned long (*)(char*, double*))ReadCommandLineDouble, // +160 command_line_float_get
    (SWITCH_ENUM (*)(char*))GetCommandLineOptionState, // +164 command_line_switch_exists
    (unsigned long (*)(char*, char*, unsigned long*))ReadApplicationProfileInteger, // +168 configuration_int_get
    (unsigned long (*)(char*, char*, unsigned long))WriteApplicationProfileInteger, // +172 configuration_int_set
    (unsigned long (*)(char*, char*, unsigned long*, unsigned long))ReadApplicationProfileIntegerArray, // +176 configuration_int_array_get
    (unsigned long (*)(char*, char*, unsigned long*, unsigned long))WriteApplicationProfileIntegerArray, // +180 configuration_int_array_set
    (unsigned long (*)(char*, char*, double*))ReadApplicationProfileDouble, // +184 configuration_float_get
    (unsigned long (*)(char*, char*, double))WriteApplicationProfileDouble, // +188 configuration_float_set
    (unsigned long (*)(char*, char*, double*, unsigned long))ReadApplicationProfileDoubleArray, // +192 configuration_float_array_get
    (unsigned long (*)(char*, char*, double*, unsigned long))WriteApplicationProfileDoubleArray, // +196 configuration_float_array_set
    (unsigned long (*)(char*, char*, char*, unsigned long))ReadApplicationProfileString, // +200 configuration_string_get
    (unsigned long (*)(char*, char*, char*))WriteApplicationProfileString, // +204 configuration_string_set
    (unsigned long (*)(char*, char*, unsigned long*, char*, FILETYPE))ReadPrivateProfileInteger, // +208 configuration_int_get_private
    (unsigned long (*)(char*, char*, unsigned long, char*, FILETYPE))WritePrivateProfileInteger, // +212 configuration_int_set_private
    (unsigned long (*)(char*, char*, unsigned long*, unsigned long, char*, FILETYPE))ReadPrivateProfileIntegerArray, // +216 configuration_int_array_get_private
    (unsigned long (*)(char*, char*, unsigned long*, unsigned long, char*, FILETYPE))WritePrivateProfileIntegerArray, // +220 configuration_int_array_set_private
    (unsigned long (*)(char*, char*, double*, char*, FILETYPE))ReadPrivateProfileDouble, // +224 configuration_float_get_private
    (unsigned long (*)(char*, char*, double, char*, FILETYPE))WritePrivateProfileDouble, // +228 configuration_float_set_private
    (unsigned long (*)(char*, char*, double*, unsigned long, char*, FILETYPE))ReadPrivateProfileDoubleArray, // +232 configuration_float_array_get_private
    (unsigned long (*)(char*, char*, double*, unsigned long, char*, FILETYPE))WritePrivateProfileDoubleArray, // +236 configuration_float_array_set_private
    (unsigned long (*)(char*, char*, char*, unsigned long, char*, FILETYPE))ReadPrivateProfileString, // +240 configuration_string_get_private
    (unsigned long (*)(char*, char*, char*, char*, FILETYPE))WritePrivateConfigurationString, // +244 configuration_string_set_private
    (unsigned long (*)(char*))ClearApplicationProfileSection, // +248 configuration_section_clear
    (unsigned long (*)(char*, char*, FILETYPE))ClearPrivateProfileSection, // +252 configuration_section_clear_private
    (int (*)(char*))HasApplicationProfileSection, // +256 configuration_section_exists
    (int (*)(char*, char*, FILETYPE))HasPrivateProfileSection, // +260 configuration_section_exists_private
    AddDialogPage, // +264 dialog_add_page
    ShowDialog, // +268 dialog_show
    ShowModelessDialog, // +272 dialog_show_modeless
    UpdateModelessDialogs, // +276 dialog_update_modeless
    ShowModelessDialog, // +280 dialog_show_wizard
    (unsigned long (*)(char*))CreateFileDirectory, // +284 directory_create
    (unsigned long (*)(void**, unsigned long*, int))TestPlayLobbyStartup, // +288 direct_play_lobby_startup_test
    (unsigned long (*)(void*, void**))ConnectPlayLobby, // +292 direct_play_lobby_connect
    (unsigned long (*)(void**))CreatePlayLobby, // +296 direct_play_lobby_interface_create
    DumpScreen, // +300 dump_screen
    GetApplicationDirectory, // +304 file_app_dir
    (unsigned long (*)(unsigned long*, char*, FILETYPE))GetFileRecordAttributes, // +308 file_attributes_get
    (unsigned long (*)(unsigned long, char*, FILETYPE))SetFileRecordAttributes, // +312 file_attributes_set
    CloseFileRecord, // +316 file_close
    CloseFileRecordOrAbort, // +320 file_close_abort
    (unsigned long (*)(char*, FILETYPE, char*, FILETYPE))CopyTypedFile, // +324 file_copy
    (unsigned long (*)(AFILE**, char*, FILETYPE))CreateFileRecord, // +328 file_create
    (unsigned long (*)(char*, FILETYPE))DeleteTypedFile, // +332 file_delete
    (unsigned long (*)(char*, UINT64*))GetFreeDiskSpace, // +336 file_disk_space_free
    GetFileDiskType, // +340 file_disk_type
    (unsigned long (*)(char*, FILETYPE))FileExists, // +344 file_exist
    CloseFileSearch, // +348 file_find_close
    NextFileSearch, // +352 file_find_next
    (unsigned long (*)(void**, char*, char*, FILETYPE))OpenFileSearch, // +356 file_find_open
    (int (*)(char*))IsNetworkPath, // +360 file_is_network_path
    (unsigned long (*)(char*, FILETYPE, char*, FILETYPE))MoveTypedFile, // +364 file_move
    (unsigned long (*)(char*, FILETYPE, unsigned long*))GetFileNameLength, // +368 file_name_length
    (unsigned long (*)(char*, char*))GetTemporaryFileName, // +372 file_name_temp
    (unsigned long (*)(char*))ValidateFileName, // +376 file_name_valid
    (unsigned long (*)(AFILE**, char*, FILETYPE, FILEMODE))OpenFileRecord, // +380 file_open
    (void (*)(AFILE**, char*, FILETYPE, FILEMODE))OpenFileRecordOrAbort, // +384 file_open_abort
    (unsigned long (*)(char*, char*, char*, char*))BuildFilePath, // +388 file_path_make
    (unsigned long (*)(char*, char*, char*, char*, FILETYPE*))SplitFilePath, // +392 file_path_split
    (unsigned long (*)(char*))ValidateFilePath, // +396 file_path_valid
    GetFileRecordPosition, // +400 file_position_get
    SetFileRecordPosition, // +404 file_position_set
    SetFileRecordPositionOrAbort, // +408 file_position_set_abort
    ReadFileRecord, // +412 file_read
    ReadFileRecordOrAbort, // +416 file_read_abort
    GetFileRecordSize, // +420 file_size_get
    SetFileRecordSize, // +424 file_size_set
    RegisterFileType, // +428 file_type_register
    WriteFileRecord, // +432 file_write
    CreateImage, // +436 image_create
    DestroyImage, // +440 image_destroy
    ResizeImage, // +444 image_resize
    CountJoysticks, // +448 joystick_count
    GetJoystickData, // +452 joystick_get
    GetJoystickType, // +456 joystick_type_get
    SenseJoystick, // +460 joystick_sense
    JoystickCodeToString, // +464 joystick_code_to_string
    JoystickStringToCode, // +468 joystick_string_to_code
    CreateKeyboard, // +472 keyboard_create
    DestroyKeyboard, // +476 keyboard_destroy
    EnumerateKeyboard, // +480 keyboard_enumerate
    LoadKeyboard, // +484 keyboard_load
    EnableKeyboard, // +488 keyboard_enable
    DisableKeyboard, // +492 keyboard_disable
    EmptyKeyboard, // +496 keyboard_empty
    RegisterKeyboardKeys, // +500 keyboard_key_register
    UnregisterKeyboardKeys, // +504 keyboard_key_unregister
    QueryKeyboardKeys, // +508 keyboard_key_query
    KeyboardCodeToString, // +512 keyboard_code_to_string
    KeyboardStringToCode, // +516 keyboard_string_to_code
    TranslateNumpadKeys, // +520 keyboard_translate_stupid_numpad_keys
    (unsigned long (*)(int, unsigned long, void**, int))AllocateMemory, // +524 memory_alloc
    (unsigned long (*)(int, unsigned long, void**))ReallocateMemory, // +528 memory_realloc
    (unsigned long (*)(void**))FreeMemory, // +532 memory_free
    (unsigned long (*)(void*, unsigned char, unsigned long))FillMemoryBlock, // +536 memory_set
    (unsigned long (*)(void*, void*, unsigned long))MoveMemoryBlock, // +540 memory_copy
    GetMemorySize, // +544 memory_size_get
    SetMemorySize, // +548 memory_size_set
    (long (*)(void*, void*, unsigned long))CompareMemoryBlocks, // +552 memory_compare
    (void (*)(void*, unsigned long, unsigned long, int (*)(void*, void*)))SortMemory, // +556 memory_sort
    (void (*)(void*, void*, unsigned long))ExchangeMemoryBlocks, // +560 memory_swap
    (void* (*)(void*, void*, unsigned long, unsigned long, int (*)(void*, void*)))SearchMemory, // +564 memory_search
    ValidateMemoryHeaps, // +568 memory_validate
    CreateApplicationMenu, // +572 menu_create
    DestroyApplicationMenu, // +576 menu_destroy
    AppendMenuEntry, // +580 menu_append
    AppendMenuEntries, // +584 menu_append_indirect
    InsertMenuEntry, // +588 menu_insert
    InsertMenuEntries, // +592 menu_insert_indirect
    SetMenuEntryAttributes, // +596 menu_attribute_set
    GetMenuEntryAttributes, // +600 menu_attribute_get
    DeleteMenuEntry, // +604 menu_delete
    ReplaceMenuEntryId, // +608 menu_replace_id
    ReplaceMenuEntryText, // +612 menu_replace_text
    MenuEntryExists, // +616 menu_exists
    LoadApiModule, // +620 module_load
    UnloadApiModule, // +624 module_unload
    StartMouseYoke, // +628 mouse_as_yoke_start
    StopMouseYoke, // +632 mouse_as_yoke_stop
    RegisterMouseSense, // +636 mouse_sense_register
    UpdateMouseSense, // +640 mouse_sense_update
    UnregisterMouseSense, // +644 mouse_sense_unregister
    SetMouseSenseHelp, // +648 mouse_sense_help_set
    GetApplicationPalette, // +652 palette_get
    SetApplicationPalette, // +656 palette_set
    (unsigned long (*)(char*, void**))RegisterResourceFile, // +660 resource_file_register
    (unsigned long (*)(FS6LINK*, void**))RegisterModuleResources, // +664 resource_file_register_self
    (unsigned long (*)(void*))UnregisterResourceModule, // +668 resource_file_unregister
    (unsigned long (*)(unsigned long, char*, unsigned long))LoadResourceString, // +672 resource_string_get
    (unsigned long (*)(unsigned long, char**))LoadResourceStringAllocated, // +676 resource_string_get_alloc
    (char* (*)(char*, char*))CopyString, // +680 string_copy
    (char* (*)(char*, char*, unsigned long))CopyStringBounded, // +684 string_copy_n
    (char* (*)(char*, char*))AppendString, // +688 string_concatenate
    (char* (*)(char*))DuplicateString, // +692 string_duplicate
    (unsigned long (*)(char*))StringLength, // +696 string_length
    (long (*)(char*, char*))CompareStrings, // +700 string_compare
    (long (*)(char*, char*))CompareStringsIgnoreCase, // +704 string_compare_ignore_case
    (unsigned long (*)(char*, char*, unsigned long))ShrinkString, // +708 string_shrink
    RemoveStringCharacter, // +712 string_strip_char
    IsSoundDeviceAvailable, // +716 sound_device_available
    SetSoundFocus, // +720 sound_focus
    RegisterSound, // +724 sound_register
    (unsigned long (*)(void*, TSOUND, void*, SOUND_REQUEST*, REG_CTRL))AppendSound, // +728 sound_append
    UnregisterSound, // +732 sound_unregister
    PlayRegisteredSound, // +736 sound_play
    SetSoundRate, // +740 sound_rate
    GetSoundStatus, // +744 sound_status_get
    SetSoundVolume, // +748 sound_volume_set
    SetSoundPanning, // +752 sound_panning_set
    StopSound, // +756 sound_stop
    (void* (*)(void*))AppendRecord, // +760 table_create_entry
    (void (*)(void*))ReleaseRecordArray, // +764 table_deinit
    (void (*)(void*, void*))RemoveRecord, // +768 table_delete_entry
    (void (*)(void*))ResetRecordCount, // +772 table_delete_all
    (void* (*)(void*, void*, void* (*)(void*, void*)))VisitRecords, // +776 table_enumerate_entry
    (void* (*)(void*, void*, void* (*)(void*, void*)))VisitRecordsReverse, // +780 table_enumerate_entry_reverse
    (void* (*)(void*, unsigned long, void*, unsigned long, int))FindRecord, // +784 table_find_entry
    RegisterTimer, // +788 timer_register
    PrintAppWindowTextClipped, // +792 app_window_print_clip
    ProcessHardwareSettings, // +796 hardware_settings
    IsDirectPlayAvailable, // +800 direct_play_available
    (unsigned long (*)(void*, void*))EnumeratePlayProviders, // +804 direct_play_enumerate
    (unsigned long (*)(_GUID*, void**))CreatePlayInterface, // +808 direct_play_interface_create
    (unsigned long (*)(char*, FILETYPE, FILEMODE, void**, unsigned long*))MapTypedFile, // +812 file_memory_map
    UnmapTypedFile, // +816 file_memory_unmap
    GetFileRecordTime, // +820 file_get_time
    (char* (*)(char*))NextStringCharacter, // +824 string_char_next
    (char* (*)(char*, char*))PreviousStringCharacter, // +828 string_char_previous
    (int (*)(char*, char*))HasApplicationProfileKeyword, // +832 configuration_keyword_exists
    (int (*)(char*, char*, char*, FILETYPE))HasPrivateProfileKeyword, // +836 configuration_keyword_exists_private
    SetAppWindowColorTable, // +840 app_window_colortable_set
    (unsigned long (*)(AWIND*, void**))GetAppWindowDC, // +844 app_window_getdc
    (unsigned long (*)(AWIND*, void*))ReleaseAppWindowDC, // +848 app_window_releasedc
    IncrementApiModuleReferences, // +852 module_ref_count_increment
    (unsigned long (*)(unsigned long, void*))GetApplicationFont, // +856 app_get_font
    (unsigned long (*)(char*, FILETYPE))FlushConfigurationFile  // +860 configuration_flush
};
