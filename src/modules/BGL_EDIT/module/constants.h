#ifndef BGL_EDIT_CONSTANTS_H
#define BGL_EDIT_CONSTANTS_H

// Formats of formatValue and parseValue in NUMERIC.DLL
#define FORMAT_INTEGER 0x00
#define FORMAT_SHORT 0x04
#define FORMAT_DEGREES 0x0e
#define FORMAT_LONGITUDE 0x14
#define FORMAT_LATITUDE 0x15
#define FORMAT_COUNT 0x1a
#define FORMAT_HEX 0x1b
#define FORMAT_ALTITUDE 0x38
#define FORMAT_FIXED8 0x5b // 8 bits of fraction
#define FORMAT_PLAIN 0x10000 // Without a unit

// Arguments and result of showMessage in UTIL.DLL
#define BUTTON_OK 1
#define BUTTON_CANCEL 2
#define BUTTON_YES 0x40
#define BUTTON_NO 0x80
#define ICON_WARNING 1

// Actions of setEditedObject in G3D.DLL
#define EDITED_OBJECT_NONE 0
#define EDITED_OBJECT_VIEW 1 // Data is the position
#define EDITED_OBJECT_SELECT 2 // Data is the position
#define EDITED_OBJECT_DELETE 4

#endif
