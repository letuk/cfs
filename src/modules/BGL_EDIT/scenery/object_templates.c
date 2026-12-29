#include "scenery/object_templates.h"

// GLOBAL: BGL_EDIT 0x206ae210
ObjectTemplates g_objectTemplates = {
    {
        SCENERY_ADDCAT, 10, SCENERY_CAT_RUNWAY,
        SCENERY_JUMP, 0x46,
        SCENERY_TEXTURE_RUNWAY, { 0 }, 0, 0, 0, { 0 }, 0, { 0 },
        SCENERY_RETURN
    },
    {
    { SCENERY_IFIN1, 0x74, SCENERY_IMAGE_COMPLEXITY, 0, 0x7fff },
    {
        { SCENERY_CRASH_INDIRECT, 0x42, 0x16, 0x36, 0, 0 },
        SCENERY_SHADOW_CALL, 12,
        SCENERY_ADDOBJ, SCENERY_ADDOBJ_OFFSET,
        SCENERY_JUMP, 0x58,
        SCENERY_SCALE_AGL, 0x52, 0, 0, 0, SCENERY_UNIT_SCALE, { 0 },
        { {
            SCENERY_INSTANCE_CALL, SCENERY_INSTANCE_OFFSET, 0, 0, 0, SCENERY_RETURN,
            {
                SCENERY_BUILDING, 0x26, 1, { 0, 0, 0, 0 },
                20, 10, 50, 5, 50,
                { 0x100, 0x100, 0x200, 0xa00, 0x400, 0x400, 0x400 }
            }
        } }
    },
    SCENERY_RETURN
    },
    {
    { SCENERY_IFIN1, 0x68, SCENERY_IMAGE_COMPLEXITY, 0, 0x7fff },
    { SCENERY_CRASH_INDIRECT, 0x36, 0x16, 0, 0, 0 },
    SCENERY_SHADOW_CALL, 12,
    SCENERY_ADDOBJ, SCENERY_ADDOBJ_OFFSET,
    SCENERY_JUMP, 0x4c,
    SCENERY_SCALE_AGL, 0x46, 0, 0, 0, SCENERY_UNIT_SCALE, { 0 },
    {
        SCENERY_BUILDING, 0x26, 1, { 0, 0, 0, 0 },
        20, 10, 50, 5, 50,
        { 0x100, 0x100, 0x200, 0xa00, 0x400, 0x400, 0x400 }
    },
    SCENERY_RETURN
    }
};
