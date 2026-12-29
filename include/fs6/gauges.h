#ifndef FS6_GAUGES_H
#define FS6_GAUGES_H

// Interface between the panel system (PANELS.DLL, module 15) and gauge modules.
// The layouts are verified against the data of the retail gauge modules (header version 650).
// Type, member and constant names follow the public Flight Simulator panel SDK,
// whose later versions append members to several of these structures.
#include <windows.h>
#include <stddef.h>
#include "fs6link.h"
#include "mouse_rectangles.h"

#ifdef __cplusplus
extern "C" {
#endif

// Doubles in elements are not aligned to eight bytes.
#pragma pack(push, 4)

#define GAUGE_HEADER_VERSION_CFS1 650
#define MODULE_ID_PANELS 15
#define MODULE_ID_GAUGE 19

typedef struct IMAGE IMAGE;
typedef struct GAUGEHDR GAUGEHDR;
typedef struct ELEMENT_HEADER ELEMENT_HEADER;

// Simulator variables that a gauge can display.
typedef enum GAUGE_TOKEN {
    MODULE_VAR_NONE = 0,
    CLOCK_HOUR = 0x03,
    CLOCK_MINUTE = 0x04,
    AIRSPEED = 0x3d,
    VERTICAL_SPEED = 0x41,
    TURN_COORDINATOR_BALL_POS = 0x45,
    DELTA_HEADING_RATE = 0x46,
    ALT_FROM_BAROMETRIC_PRESSURE = 0x4a,
    ATTITUDE_INDICATOR_PITCH_DEGREES = 0x4e,
    ATTITUDE_INDICATOR_BANK_DEGREES = 0x50,
    PLANE_HEADING_DEGREES_GYRO = 0x54,
    FUEL_QUANTITY_CENTER = 0x131,
    FUEL_TANK_SELECTOR = 0x133,
    FLAPS_HANDLE_POS = 0x148,
    FLAPS_POS_RIGHT = 0x14a,
    GEAR_POS_NOSE = 0x14c,
    GEAR_POS_LEFT = 0x14d,
    GEAR_POS_RIGHT = 0x14e,
    FUEL_QUANTITY_CENTER2 = 0x181,
    TOTAL_FUEL_QUANTITY_GALLONS = 0x182,
    SELECTED_FUEL_QUANTITY_GALLONS = 0x183,
    RECIP_ENGINE1_ENGINE_RPM = 0x186,
    RECIP_ENGINE1_MANIFOLD_PRESSURE = 0x187,
    RECIP_ENGINE1_THROTTLE_LEVER_POS = 0x188,
    RECIP_ENGINE1_MIXTURE_LEVER_POS = 0x189,
    RECIP_ENGINE1_PROP_LEVER_POS = 0x18a,
    RECIP_ENGINE1_LEFT_MAGNETO = 0x18f,
    RECIP_ENGINE1_RIGHT_MAGNETO = 0x190,
    RECIP_ENGINE1_STARTER = 0x191,
    RECIP_ENGINE1_CHT_DEGR = 0x19f,
    RECIP_ENGINE1_OIL_TEMP_DEGR = 0x1a0,
    RECIP_ENGINE1_RADIATOR_DEGR = 0x1a1,
    RECIP_ENGINE1_OIL_PRESS_PSF = 0x1a2,
    RECIP_ENGINE1_FUEL_PRESSURE_PSF = 0x1a9
} GAUGE_TOKEN;

// Values of FUEL_TANK_SELECTOR and of the event that sets it.
typedef enum FUEL_TANK {
    FUEL_TANK_SELECTOR_OFF = 0,
    FUEL_TANK_SELECTOR_ALL = 1,
    FUEL_TANK_SELECTOR_LEFT = 2,
    FUEL_TANK_SELECTOR_RIGHT = 3,
    FUEL_TANK_SELECTOR_LEFT_AUX = 4,
    FUEL_TANK_SELECTOR_CENTER = 6,
    FUEL_TANK_SELECTOR_CENTER2 = 7,
    FUEL_TANK_SELECTOR_CENTER3 = 8
} FUEL_TANK;

// The panel system stores numeric variables as doubles, enumerations as integers.
typedef union UNIVERSAL_VAR {
    double n;
    int b;
    void* p;
} UNIVERSAL_VAR;

typedef struct MODULE_VAR {
    GAUGE_TOKEN id; // +0
    void* var_ptr; // +4
    int var_type; // +8
    UNIVERSAL_VAR var_value; // +0xc
    UNIVERSAL_VAR var_old; // +0x14
} MODULE_VAR;

typedef double (*PMODULE_VAR_CB)(MODULE_VAR* variable);
typedef double (*PFN_FLOAT64)(double value);

// Position of the needle tip on the dial for a value. Gauges leave `degrees`,
// which the panel system calculates, at zero.
typedef struct NONLINEARITY {
    PIXPOINT pt;
    double value;
    double degrees;
} NONLINEARITY;

typedef enum FAILURE_KEY {
    FAIL_NONE = 0,
    FAIL_SYSTEM_ELECTRICAL,
    FAIL_SYSTEM_ENGINE,
    FAIL_SYSTEM_PITOT_STATIC,
    FAIL_SYSTEM_VACUUM,
    FAIL_GAUGE_ADF,
    FAIL_GAUGE_AIRSPEED,
    FAIL_GAUGE_ALTIMETER,
    FAIL_GAUGE_ATTITUDE,
    FAIL_GAUGE_COMMUNICATIONS,
    FAIL_GAUGE_FUEL_INDICATORS,
    FAIL_GAUGE_GYRO_HEADING,
    FAIL_GAUGE_MAGNETIC_COMPASS,
    FAIL_GAUGE_NAVIGATION,
    FAIL_GAUGE_NAVIGATION_VOR1,
    FAIL_GAUGE_NAVIGATION_VOR2,
    FAIL_GAUGE_NAVIGATION_BOTH,
    FAIL_GAUGE_TRANSPONDER,
    FAIL_GAUGE_TURN_COORDINATOR,
    FAIL_GAUGE_VERTICAL_SPEED
} FAILURE_KEY;

typedef enum FAILURE_ACTION {
    FAIL_ACTION_NONE = 0,
    FAIL_ACTION_FREEZE,
    FAIL_ACTION_ZERO,
    FAIL_ACTION_NO_DRAW,
    FAIL_ACTION_COVER
} FAILURE_ACTION;

// A record with FAIL_NONE ends the list of an element.
typedef struct FAILURE_RECORD {
    FAILURE_KEY key;
    FAILURE_ACTION action;
    int initialized;
} FAILURE_RECORD;

typedef struct IMAGE_SET {
    IMAGE* final;
    IMAGE* source;
    IMAGE* reserved1;
    IMAGE* reserved2;
} IMAGE_SET;

// ELEMENT_HEADER::image_flags
#define IMAGE_USE_TRANSPARENCY 0x0001
#define IMAGE_USE_ERASE 0x0002
#define IMAGE_USE_BRIGHT 0x0004
#define IMAGE_NO_STATIC_BLENDING 0x0010
#define IMAGE_BILINEAR_GRAY 0x0040
#define IMAGE_CONTAINS_NO_MASK 0x0200
#define IMAGE_SPRITE_FORCE_TRANS 0x0400

typedef enum ELEMENT_TYPE {
    ELEMENT_TYPE_STATIC_IMAGE,
    ELEMENT_TYPE_NEEDLE,
    ELEMENT_TYPE_STRING,
    ELEMENT_TYPE_SLIDER,
    ELEMENT_TYPE_ICON,
    ELEMENT_TYPE_MOVING_IMAGE,
    ELEMENT_TYPE_SPRITE
} ELEMENT_TYPE;

// Common start of all elements. The elements of a gauge form a tree: each one
// is drawn before the elements of its zero-terminated list `next_element`.
struct ELEMENT_HEADER {
    ELEMENT_TYPE element_type; // +0
    int resource_id; // +4
    PIXPOINT position; // +8
    PIXPOINT previous_position; // +0x10
    PIXPOINT ofs; // +0x18
    GAUGEHDR* gauge_header; // +0x20
    ELEMENT_HEADER* previous_element; // +0x24
    ELEMENT_HEADER** next_element; // +0x28
    FAILURE_RECORD* failure_systems; // +0x2c
    unsigned long image_flags; // +0x30
    unsigned long aircraft_special_instrumentation; // +0x34
    unsigned long reserved; // +0x38
};
typedef char CheckElementHeader[sizeof(ELEMENT_HEADER) == 0x3c ? 1 : -1];

typedef struct ELEMENT_STATIC_IMAGE {
    ELEMENT_HEADER header;
    IMAGE_SET image_data;
    IMAGE* save_buffer;
    HDC hdc;
    HBITMAP hbmp;
    HBITMAP reserved1;
} ELEMENT_STATIC_IMAGE;
typedef char CheckElementStaticImage[sizeof(ELEMENT_STATIC_IMAGE) == 0x5c ? 1 : -1];

typedef struct ELEMENT_NEEDLE ELEMENT_NEEDLE;
typedef double (*PNEEDLE_UPDATE_CALLBACK)(ELEMENT_NEEDLE* element);
struct ELEMENT_NEEDLE {
    ELEMENT_HEADER header;
    MODULE_VAR source_var; // +0x3c
    PMODULE_VAR_CB source_var_cb; // +0x58
    PFN_FLOAT64 display_value_fn;
    PFN_FLOAT64 angle_fn;
    PFN_FLOAT64 lag_fn;
    PIXPOINT reference; // +0x68
    NONLINEARITY* nonlinearity_table; // +0x70
    unsigned int nonlinearity_table_size;
    int max_degrees_per_tick;
    double readout_goal;
    double theta_goal;
    double theta;
    PIXPOINT reference_old;
    PIXPOINT corners[4];
    IMAGE_SET needle_data;
    IMAGE* texture_data;
    unsigned int texture_handle;
    IMAGE* save_buffer;
    PIXPOINT save_position;
    PNEEDLE_UPDATE_CALLBACK update_cb; // +0xe0
};
typedef char CheckElementNeedle[offsetof(ELEMENT_NEEDLE, update_cb) == 0xe0 ? 1 : -1];

typedef struct ELEMENT_SLIDER ELEMENT_SLIDER;
typedef double (*PSLIDER_UPDATE_CALLBACK)(ELEMENT_SLIDER* element);
struct ELEMENT_SLIDER {
    ELEMENT_HEADER header;
    MODULE_VAR source_var_x; // +0x3c
    PMODULE_VAR_CB source_var_x_cb;
    double scale_x;
    PFN_FLOAT64 lag_fn_x;
    MODULE_VAR source_var_y; // +0x68
    PMODULE_VAR_CB source_var_y_cb;
    double scale_y;
    PFN_FLOAT64 lag_fn_y;
    IMAGE_SET slider_data;
    IMAGE* save_buffer;
    PSLIDER_UPDATE_CALLBACK update_x_cb; // +0xa8
    PSLIDER_UPDATE_CALLBACK update_y_cb; // +0xac
};
typedef char CheckElementSlider[sizeof(ELEMENT_SLIDER) == 0xb0 ? 1 : -1];

typedef enum ICON_SWITCH_TYPE {
    ICON_SWITCH_TYPE_SET_CUR_ICON = 0,
    ICON_SWITCH_TYPE_SET_CUR_USING_RANGE = 1,
    ICON_SWITCH_TYPE_STEP_TO = 3,
    ICON_SWITCH_TYPE_STEP_TO_USING_RANGE = 4
} ICON_SWITCH_TYPE;

typedef struct ELEMENT_ICON ELEMENT_ICON;
typedef double (*PICON_UPDATE_CALLBACK)(ELEMENT_ICON* element);
struct ELEMENT_ICON {
    ELEMENT_HEADER header;
    MODULE_VAR source_var; // +0x3c
    PMODULE_VAR_CB source_var_cb; // +0x58
    ICON_SWITCH_TYPE switch_type;
    int switch_count;
    double scale; // +0x64
    int offset;
    int num_icons;
    int cur_icon;
    int dst_icon;
    IMAGE_SET* picon_data;
    IMAGE* save_buffer;
    PICON_UPDATE_CALLBACK update_cb; // +0x84
};
typedef char CheckElementIcon[sizeof(ELEMENT_ICON) == 0x88 ? 1 : -1];

typedef struct ELEMENT_MOVING_IMAGE ELEMENT_MOVING_IMAGE;
typedef double (*PMOVING_IMAGE_UPDATE_CALLBACK)(ELEMENT_MOVING_IMAGE* element);
struct ELEMENT_MOVING_IMAGE {
    ELEMENT_HEADER header;
    MODULE_VAR source_var_x; // +0x3c
    PMODULE_VAR_CB source_var_x_cb;
    double min_x;
    double max_x;
    PFN_FLOAT64 lag_x;
    MODULE_VAR source_var_y; // +0x70
    PMODULE_VAR_CB source_var_y_cb;
    double min_y;
    double max_y;
    PFN_FLOAT64 lag_y;
    double scale_x;
    double scale_y;
    double offset_x;
    double offset_y;
    PIXPOINT save_position;
    IMAGE_SET image_data;
    IMAGE_SET local_mask_data;
    IMAGE* mask_data;
    IMAGE* save_buffer;
    PMOVING_IMAGE_UPDATE_CALLBACK update_x_cb; // +0xf4
    PMOVING_IMAGE_UPDATE_CALLBACK update_y_cb; // +0xf8
};
typedef char CheckElementMovingImage[sizeof(ELEMENT_MOVING_IMAGE) == 0xfc ? 1 : -1];

typedef struct ELEMENT_SPRITE ELEMENT_SPRITE;
typedef double (*PSPRITE_UPDATE_CALLBACK)(ELEMENT_SPRITE* element);
struct ELEMENT_SPRITE {
    ELEMENT_HEADER header;
    MODULE_VAR source_var_x; // +0x3c
    PMODULE_VAR_CB source_var_x_cb;
    double scale_x;
    MODULE_VAR source_var_y; // +0x64
    PMODULE_VAR_CB source_var_y_cb;
    double scale_y;
    MODULE_VAR source_var_0; // +0x8c
    PMODULE_VAR_CB source_var_0_cb;
    double scale_0;
    float texture_scale_x; // +0xb4
    float texture_scale_y;
    PIXPOINT reference;
    PIXPOINT reference_old;
    PIXPOINT corners[4];
    PIXPOINT texture_corners[4];
    IMAGE_SET sprite_data;
    IMAGE* texture_data;
    unsigned int texture_handle;
    IMAGE_SET local_mask_data;
    IMAGE* mask_data;
    IMAGE* save_buffer;
    PSPRITE_UPDATE_CALLBACK update_x_cb; // +0x13c
    PSPRITE_UPDATE_CALLBACK update_y_cb; // +0x140
    PSPRITE_UPDATE_CALLBACK update_0_cb; // +0x144
};
typedef char CheckElementSprite[sizeof(ELEMENT_SPRITE) == 0x148 ? 1 : -1];

// `service_id` of a gauge callback, called before and after each routine.
#define PANEL_SERVICE_PRE_QUERY 0
#define PANEL_SERVICE_POST_QUERY 1
#define PANEL_SERVICE_PRE_INSTALL 2
#define PANEL_SERVICE_POST_INSTALL 3
#define PANEL_SERVICE_PRE_INITIALIZE 4
#define PANEL_SERVICE_POST_INITIALIZE 5
#define PANEL_SERVICE_PRE_UPDATE 6
#define PANEL_SERVICE_POST_UPDATE 7

typedef void (*PGAUGE_CALLBACK)(GAUGEHDR* gauge, int service_id, unsigned int extra_data);

struct GAUGEHDR {
    unsigned int gauge_header_version; // +0
    char* gauge_name; // +4
    ELEMENT_HEADER** elements_list; // +8, a pointer to the background element
    void (*query_routine)(void); // +0xc
    void (*install_routine)(void* resource_file_handle); // +0x10
    void (*initialize_routine)(void); // +0x14
    void (*update_routine)(void); // +0x18
    void (*generate_routine)(unsigned int phase); // +0x1c
    void (*draw_routine)(void); // +0x20
    void (*kill_routine)(void); // +0x24
    void* reserved1;
    unsigned int size_x_mm; // +0x2c
    unsigned int size_y_mm; // +0x30
    float x_adjust; // +0x34, scale from the drawn size to the panel
    float y_adjust; // +0x38
    void* reserved2;
    void* reserved3;
    PIXPOINT position; // +0x44
    void* reserved4;
    MOUSERECT* mouse_rect; // +0x50
    PGAUGE_CALLBACK gauge_callback; // +0x54
    unsigned int user_data; // +0x58
    char* parameters; // +0x5c, text behind the gauge name in PANEL.CFG
    char* usage; // +0x60
    int reserved5;
    void* reserved6;
};
typedef char CheckGaugeHeader[
    offsetof(GAUGEHDR, parameters) == 0x5c && sizeof(GAUGEHDR) == 0x6c ? 1 : -1];

// Linkage of PANELS.DLL as far as gauges use it.
typedef struct PANELS {
    FS6LINK header;
    void* unknown18[18];
    void (*element_list_query)(ELEMENT_HEADER* element); // +0x60
    void (*element_list_install)(ELEMENT_HEADER* element, void* resource_file_handle); // +0x64
    void (*element_list_initialize)(ELEMENT_HEADER* element); // +0x68
    void (*element_list_update)(ELEMENT_HEADER* element); // +0x6c
    void (*element_list_generate)(ELEMENT_HEADER* element, unsigned int phase); // +0x70
    void (*element_list_plot)(ELEMENT_HEADER* element); // +0x74
    void (*element_list_erase)(ELEMENT_HEADER* element); // +0x78
    void (*element_list_kill)(ELEMENT_HEADER* element); // +0x7c
    void* unknown80[4];
    int (*trigger_key_event)(int event_id, unsigned int value); // +0x90
    void* unknown94;
    void (*initialize_var)(MODULE_VAR* variable); // +0x98
    void* unknown9c;
    void (*lookup_var)(MODULE_VAR* variable); // +0xa0
} PANELS;
typedef char CheckPanels[offsetof(PANELS, lookup_var) == 0xa0 ? 1 : -1];

typedef struct GAUGESIMPORT {
    struct {
        int fnID;
        PANELS* fnptr;
    } PANELSentry;
    struct {
        int fnID;
        void* fnptr;
    } nullentry;
} GAUGESIMPORT;

// The loader takes the gauges of a module from the zero-terminated array.
#pragma warning(disable: 4200)
typedef struct GAUGESLINKAGE {
    FS6LINK header;
    GAUGEHDR* gauge_header_ptr[];
} GAUGESLINKAGE;

extern __declspec(dllexport) GAUGESIMPORT ImportTable;
extern __declspec(dllexport) GAUGESLINKAGE Linkage;

#define element_list_query (ImportTable.PANELSentry.fnptr->element_list_query)
#define element_list_install (ImportTable.PANELSentry.fnptr->element_list_install)
#define element_list_initialize (ImportTable.PANELSentry.fnptr->element_list_initialize)
#define element_list_update (ImportTable.PANELSentry.fnptr->element_list_update)
#define element_list_generate (ImportTable.PANELSentry.fnptr->element_list_generate)
#define element_list_plot (ImportTable.PANELSentry.fnptr->element_list_plot)
#define element_list_kill (ImportTable.PANELSentry.fnptr->element_list_kill)
#define trigger_key_event (ImportTable.PANELSentry.fnptr->trigger_key_event)
#define initialize_var (ImportTable.PANELSentry.fnptr->initialize_var)
#define lookup_var (ImportTable.PANELSentry.fnptr->lookup_var)

// Element definitions. GAUGEHDR_VAR_NAME names the header of the current gauge.
// Members behind the last argument are state of the panel system and start at zero.
#define ELEMENT_START(type, resource, x, y, ofs_x, ofs_y, next, failure, flags, special) \
    { type, resource, { x, y }, { 0, 0 }, { ofs_x, ofs_y }, &GAUGEHDR_VAR_NAME, 0, \
      (ELEMENT_HEADER**)(next), failure, flags, special, 0 }

#define MAKE_STATIC(name, resource, next, failure, flags, special, x, y) \
    ELEMENT_STATIC_IMAGE name = { \
        ELEMENT_START(ELEMENT_TYPE_STATIC_IMAGE, resource, x, y, 0, 0, next, failure, flags, special) \
    };

// (x, y) is the axis on the background, (axis_x, axis_y) the axis in the needle image.
#define MAKE_NEEDLE(name, resource, next, failure, flags, special, x, y, axis_x, axis_y, \
                    source, callback, table, table_size, max_degrees) \
    ELEMENT_NEEDLE name = { \
        ELEMENT_START(ELEMENT_TYPE_NEEDLE, resource, x, y, axis_x, axis_y, next, failure, flags, special), \
        { source }, 0, 0, 0, 0, { 0, 0 }, table, table_size, max_degrees, \
        0.0, 0.0, 0.0, { 0, 0 }, { { 0, 0 } }, { 0 }, 0, 0, 0, { 0, 0 }, callback \
    };

#define MAKE_SLIDER(name, resource, next, failure, flags, special, x, y, \
                    source_x, callback_x, scale_x, source_y, callback_y, scale_y) \
    ELEMENT_SLIDER name = { \
        ELEMENT_START(ELEMENT_TYPE_SLIDER, resource, x, y, 0, 0, next, failure, flags, special), \
        { source_x }, 0, scale_x, 0, { source_y }, 0, scale_y, 0, { 0 }, 0, callback_x, callback_y \
    };

#define MAKE_ICON(name, resource, next, failure, flags, special, x, y, \
                  source, callback, switch_type, count, scale, offset) \
    ELEMENT_ICON name = { \
        ELEMENT_START(ELEMENT_TYPE_ICON, resource, x, y, 0, 0, next, failure, flags, special), \
        { source }, 0, switch_type, 0, scale, offset, count, 0, 0, 0, 0, callback \
    };

#define MAKE_MOVING(name, resource, next, failure, flags, special, x, y, \
                    source_x, callback_x, min_x, max_x, source_y, callback_y, min_y, max_y) \
    ELEMENT_MOVING_IMAGE name = { \
        ELEMENT_START(ELEMENT_TYPE_MOVING_IMAGE, resource, x, y, 0, 0, next, failure, flags, special), \
        { source_x }, 0, min_x, max_x, 0, { source_y }, 0, min_y, max_y, 0, \
        0.0, 0.0, 0.0, 0.0, { 0, 0 }, { 0 }, { 0 }, 0, 0, callback_x, callback_y \
    };

#define MAKE_SPRITE(name, resource, next, failure, flags, special, x, y, center_x, center_y, \
                    texture_scale_x, texture_scale_y, source_x, callback_x, scale_x, \
                    source_y, callback_y, scale_y, source_0, callback_0, scale_0) \
    ELEMENT_SPRITE name = { \
        ELEMENT_START(ELEMENT_TYPE_SPRITE, resource, x, y, center_x, center_y, next, failure, flags, special), \
        { source_x }, 0, scale_x, { source_y }, 0, scale_y, { source_0 }, 0, scale_0, \
        (float)(texture_scale_x), (float)(texture_scale_y), { 0, 0 }, { 0, 0 }, { { 0, 0 } }, { { 0, 0 } }, \
        { 0 }, 0, 0, { 0 }, 0, 0, callback_x, callback_y, callback_0 \
    };

// Mouse rectangles. The outer parent covers the whole gauge.
#define HELP_NONE 0
#define MOUSE_LEFTSINGLE 0x20000000
#define MOUSE_LEFTDRAG 0x00800000
#define MOUSE_DOWN_REPEAT 0x00200000

#define MOUSE_PARENT_BEGIN(x, y, width, height, help) \
    { MOUSE_RECT_PARENT, { x, y, width, height }, CURSOR_NONE, help, 0, 0, 0, 0 },
#define MOUSE_PARENT_END \
    { MOUSE_RECT_END_PARENT, { 0, 0, 0, 0 }, CURSOR_NONE, HELP_NONE, 0, 0, 0, 0 },
#define MOUSE_PARENT(x, y, width, height, help) \
    MOUSE_PARENT_BEGIN(x, y, width, height, help) MOUSE_PARENT_END
#define MOUSE_CHILD_EVENT(x, y, width, height, cursor, flags, event) \
    { MOUSE_RECT_CHILD, { x, y, width, height }, cursor, HELP_NONE, flags, event, 0, 0 },
#define MOUSE_CHILD_FUNCT(x, y, width, height, cursor, flags, function) \
    { MOUSE_RECT_CHILD, { x, y, width, height }, cursor, HELP_NONE, flags, 0, function, 0 },
#define MOUSE_BEGIN(name, help, x, y) \
    MOUSERECT name[] = { MOUSE_PARENT_BEGIN(x, y, 0, 0, help)
#define MOUSE_END \
    MOUSE_PARENT_END \
    { MOUSE_RECT_EOL, { 0, 0, 0, 0 }, CURSOR_NONE, HELP_NONE, 0, 0, 0, 0 } };

// The routines below pass the calls of the panel system for all gauges of a module back
// with the elements of the first gauge.
#define GAUGE_HEADER(width_mm, name, elements, mouse, callback) \
    GAUGEHDR GAUGEHDR_VAR_NAME = { \
        GAUGE_HEADER_VERSION_CFS1, name, elements, \
        QueryGauge, InstallGauge, InitializeGauge, UpdateGauge, GenerateGauge, DrawGauge, KillGauge, \
        0, width_mm, 0, 0.0f, 0.0f, 0, 0, { 0, 0 }, 0, mouse, callback \
    };

static void QueryGauge(void);
static void InstallGauge(void* resource_file_handle);
static void InitializeGauge(void);
static void UpdateGauge(void);
static void GenerateGauge(unsigned int phase);
static void DrawGauge(void);
static void KillGauge(void);

#pragma pack(pop)

#ifdef __cplusplus
}
#endif

#endif
