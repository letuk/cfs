#include "sky_data.h"

// GLOBAL: MAIN 0x2094d26e
SkyScenery g_skyScenery = {
    // 0x2094d26e
    {
        { 0x89, g_skyScenery.variables },
        { 0x3b, 12, 0xfb90, 0x48, 0, 0x22 },
        {
            { 0x11, 1, -1409220609, 0, 21504 },
            { 0x11, 2, 1409351679, 0, 21504 },
            { 0x11, 3, -1409286144, 400, 21504 },
            { 0x11, 4, 1409286144, 400, 21504 },
            { 0x11, 5, -1409286144, 360, -21504 },
            { 0x11, 6, 1409286144, 360, -21504 },
            { 0x11, 7, -1409220609, -360, -21504 },
            { 0x11, 8, 1409351679, -360, -21504 },
            { 0x11, 9, -1610547201, 0, 24576 },
            { 0x11, 10, 1610678271, 0, 24576 },
            { 0x11, 11, -1610612736, -60, 24576 },
            { 0x11, 12, 1610612736, -60, 24576 }
        },
        { 0x39, 0x120, 0xf79e, 1 },
        {
            {
                { 0xe, 21, -24576, 90, 8192 },
                { 0xe, 31, -24576, 90, 4096 },
                { 0xe, 41, -24576, 90, 2816 },
                { 0xe, 51, -24576, 90, 2304 },
                { 0xe, 61, -24576, 90, 1792 },
                { 0xe, 71, -24576, 90, 1536 },
                { 0xe, 81, -24576, 90, -1536 }
            },
            {
                { 0xe, 22, 24576, 90, 8192 },
                { 0xe, 32, 24576, 90, 4096 },
                { 0xe, 42, 24576, 90, 2816 },
                { 0xe, 52, 24576, 90, 2304 },
                { 0xe, 62, 24576, 90, 1792 },
                { 0xe, 72, 24576, 90, 1536 },
                { 0xe, 82, 24576, 90, -1536 }
            },
            {
                { 0xe, 23, -24576, -90, 8192 },
                { 0xe, 33, -24576, -90, 4096 },
                { 0xe, 43, -24576, -90, 2816 },
                { 0xe, 53, -24576, -90, 2304 },
                { 0xe, 63, -24576, -90, 1792 },
                { 0xe, 73, -24576, -90, 1536 },
                { 0xe, 83, -24576, -90, -1536 }
            },
            {
                { 0xe, 24, 24576, -90, 8192 },
                { 0xe, 34, 24576, -90, 4096 },
                { 0xe, 44, 24576, -90, 2816 },
                { 0xe, 54, 24576, -90, 2304 },
                { 0xe, 64, 24576, -90, 1792 },
                { 0xe, 74, 24576, -90, 1536 },
                { 0xe, 84, 24576, -90, -1536 }
            }
        },
        0x22
    },
    // 0x2094d432
    {
            0x52, 0x69bf, 0x30, 0x7fff, 5, 15, 1, 0x10,
            2, 0x10, 8, 0x10, 7, 8, 5, 15,
            1, 0x10, 2, 0x10, 6, 0x10, 5, 8,
            0x22
        },
    // 0x2094d464
    {
        { 0x76, { 0x8d, { 0, 0, 0x18, 0x8000, 0, 0, 0 }, "cloud1  .r8 " }, 0x22 },
        { 0x76, { 0x8d, { 0, 0, 0x18, 0x8000, 0, 0, 0 }, "cloud2  .r8 " }, 0x22 }
    },
    // 0x2094d4a8
    {
            0x48, 0, 0x26, 0x37c, 0, 0x26, 0x37e, 0,
            0x26, 0x380, 0, 0x26, 0x382, 0, 0x26, 0x384,
            0, 0x26, 0x386, 0, 13, 0xfd9e
        },
    // 0x2094d4d4
    {
        { 0x76, { 0x89, g_skyScenery.variables }, { 0x3a, 0xff86, 0, 0, 0, 0xf7f6, 0x23, 0xffc0, 0x23, 0x298 }, { 0x8c, DrawLowerCloudTexture }, 0x22 },
        { 0x76, { 0x89, g_skyScenery.variables }, { 0x3a, 0xff62, 0, 0, 0, 0xf7f6, 0x23, 0xff9c, 0x23, 0x2ea }, { 0x8c, DrawLowerCloudTexture }, 0x22 },
        { 0x76, { 0x89, g_skyScenery.variables }, { 0x3a, 0xff3e, 0, 0, 0, 0xf80e, 0x23, 0xff78, 0x23, 0x55e }, { 0x8c, DrawUpperCloudTexture }, 0x22 },
        { 0x76, { 0x89, g_skyScenery.variables }, { 0x3a, 0xff1a, 0, 0, 0, 0xf80e, 0x23, 0xff54, 0x23, 0x446 }, { 0x8c, DrawUpperCloudTexture }, 0x22 }
    },
    // 0x2094d564
    {
        {
            0x76, { 0x89, g_skyScenery.variables }, { 0x4c, 0x10, 0, 0, 0, 0x258, 0, 0xf7ae, 0x48, 0 },
            { 0x8c, SetCloudScale }, { 0x39, 0x1f2, 0x19b4, 0xffff },
            { 0x8d, { 0, 0, 0x18, 0x8000, 0, 0, 0 }, "cloud1  .r8 " },
            { 0x8c, SelectLowerCloudTexture }, { 0x39, 0x1c6, 0x348, 0xffff }
        },
        { { 0x89, g_skyScenery.variables }, { 0x4d, 0x1ec8, 0xf7a6, 0x1e, 0 } },
        { 0x81, 1, 0x23, 0x10, 0x81, 0 },
        { 0x8c, DrawLowerCloudTexture }, 0x22,
        {
            0x39, 0x42, 0xf79e, 2, 0x30, 0x7fff, 5, 15,
            1, 0x10, 2, 0x10, 6, 0x10, 5, 8,
            0x22, 0x39, 0xfa, 0xf79e, 2, 0x30, 0x7fff, 15,
            1, 0x10, 2, 0x10, 8, 0x10, 7, 8,
            0x22, 0x30, 0x7fff
        },
        { 0x8c, SetFullRenderBias },
        {
            0x17, 0, 0x17, 0, 0x52, 0x69a0, 5, 15,
            1, 0x10, 2, 0x10, 0x16, 0x10, 0x15, 8
        },
        { 0x8c, RestoreRenderBias },
        {
            { 0x17, 1, { 5, 15 }, { { 0x15, 0x10 }, { 0x16, 0x10 }, { 0x20, 0x10 }, { 0x1f, 8 } } },
            { 0x17, 1, { 5, 15 }, { { 0x1f, 0x10 }, { 0x20, 0x10 }, { 0x2a, 0x10 }, { 0x29, 8 } } },
            { 0x17, 1, { 5, 15 }, { { 0x29, 0x10 }, { 0x2a, 0x10 }, { 0x34, 0x10 }, { 0x33, 8 } } },
            { 0x17, 1, { 5, 15 }, { { 0x33, 0x10 }, { 0x34, 0x10 }, { 0x3e, 0x10 }, { 0x3d, 8 } } },
            { 0x17, 1, { 5, 15 }, { { 0x3d, 0x10 }, { 0x3e, 0x10 }, { 0x48, 0x10 }, { 0x47, 8 } } },
            { 0x17, 1, { 5, 15 }, { { 0x47, 0x10 }, { 0x48, 0x10 }, { 0x52, 0x10 }, { 0x51, 8 } } },
            { 0x17, 1, { 5, 15 }, { { 0x51, 0x10 }, { 0x52, 0x10 }, { 6, 0x10 }, { 5, 8 } } }
        },
        { 0x22, 0x30, 0x7fff },
        {
            { 0x17, 1, { 5, 15 }, { { 0x2b, 0x10 }, { 0x2c, 0x10 }, { 0x36, 0x10 }, { 0x35, 8 } } },
            { 0x17, 1, { 5, 15 }, { { 0x35, 0x10 }, { 0x36, 0x10 }, { 0x40, 0x10 }, { 0x3f, 8 } } },
            { 0x17, 1, { 5, 15 }, { { 0x3f, 0x10 }, { 0x40, 0x10 }, { 0x4a, 0x10 }, { 0x49, 8 } } },
            { 0x17, 1, { 5, 15 }, { { 0x49, 0x10 }, { 0x4a, 0x10 }, { 0x54, 0x10 }, { 0x53, 8 } } },
            { 0x17, 1, { 5, 15 }, { { 0x53, 0x10 }, { 0x54, 0x10 }, { 6, 0x10 }, { 5, 8 } } }
        },
        { 0x22, 0x23, 0x392 },
        { 0x8c, DrawLowerCloudLayer },
        {
            {
                {
                    0x22, { 0x89, g_skyScenery.variables }, { 0x4c, 0x10, 0, 0, 0, 0x258, 0, 0xf7ae, 0x48, 0 },
                    { 0x8c, SetCloudScale }, { 0x39, 0xffd8, 0x19b4, 0xffff },
                    { 0x8d, { 0, 0, 0x18, 0x8000, 0, 0, 0 }, "cloud1  .r8 " },
                    { 0x8c, SelectLowerCloudTexture }, { 0x39, 0xffac, 0x348, 0xffff }
                },
                { { 0x89, g_skyScenery.variables }, { 0x4d, 0x1ec8, 0xf7a8, 0x1e, 0xa2 } },
                { 0x8c, LimitCloudVisibility }, { 0x23, 0xfe12 }, { 0x8c, RestoreCloudVisibility }
            },
            {
                {
                    0x22, { 0x89, g_skyScenery.variables }, { 0x4c, 0x10, 0, 0, 0, 0x258, 0, 0xf7ae, 0x48, 0 },
                    { 0x8c, SetCloudScale }, { 0x39, 0xff62, 0x19b4, 0xffff },
                    { 0x8d, { 0, 0, 0x18, 0x8000, 0, 0, 0 }, "cloud1  .r8 " },
                    { 0x8c, SelectLowerCloudTexture }, { 0x39, 0xff36, 0x348, 0xffff }
                },
                { { 0x89, g_skyScenery.variables }, { 0x4d, 0x1ec8, 0xf7a8, 0x1e, 0xa2 } },
                { 0x8c, LimitCloudVisibility }, { 0x23, 0xfd7a }, { 0x8c, RestoreCloudVisibility }
            }
        },
        0x22
    },
    // 0x2094d870
    {
        0x76, { 0x8c, DrawLowerCloudTexture },
        {
            0x48, 0, 0x26, 0x37e, 0, 0x26, 0x382, 0,
            0x26, 0x386, 0, 0x26, 0x37c, 0, 0x26, 0x380,
            0, 0x26, 0x384, 0, 0x4f, 0x9e0, 0x9e4, 0x23
        },
        {
            0xf9c8, { 0x89, g_skyScenery.variables }, { 0x4c, 0x10, 0, 0, 0, 0x258, 0, 0xf7ae, 0x48, 0 },
            { 0x8c, SetCloudScale }, { 0x39, 0xfeb2, 0x19b4, 0xffff },
            { 0x8d, { 0, 0, 0x18, 0x8000, 0, 0, 0 }, "cloud1  .r8 " },
            { 0x8c, SelectLowerCloudTexture }, { 0x39, 0xfe86, 0x348, 0xffff }
        },
        { { 0x89, g_skyScenery.variables }, { 0x4d, 0x1ec8, 0xf7a8, 0x1e, 0xa2 } },
        { 0x23, 0xfcd0, 0x22 }
    },
    // 0x2094d914
    {
        {
            0x76, { 0x89, g_skyScenery.variables }, { 0x4c, 0x10, 0, 0, 0, 0x320, 0, 0xf7c6, 0x48, 0 },
            { 0x8c, SetCloudScale }, { 0x39, 0x5c, 0x19b4, 0xffff },
            { 0x8d, { 0, 0, 0x18, 0x8000, 0x80, 0, 0x80 }, "cloud2  .r8 " },
            { 0x8c, SelectUpperCloudTexture }, { 0x39, 0x30, 0x348, 0xffff }
        },
        { { 0x89, g_skyScenery.variables }, { 0x4d, 0x1ec8, 0xf7a6, 0x1e, 0 } },
        { 0x8c, MaximizeCloudVisibility }, { 0x23, 0xfc5e }, { 0x8c, RestoreCloudVisibility },
        { 0x8c, DrawUpperCloudTexture }, 0x22,
        { 0x23, 0x178 }, { 0x8c, DrawUpperCloudLayer },
        {
            {
                0x22, { 0x89, g_skyScenery.variables }, { 0x4c, 0x10, 0, 0, 0, 0x320, 0, 0xf7c6, 0x48, 0 },
                { 0x8c, SetCloudScale }, { 0x39, 0xffd8, 0x19b4, 0xffff },
                { 0x8d, { 0, 0, 0x18, 0x8000, 0x80, 0, 0x80 }, "cloud2  .r8 " },
                { 0x8c, SelectUpperCloudTexture }, { 0x39, 0xffac, 0x348, 0xffff }
            },
            { { 0x89, g_skyScenery.variables }, { 0x4d, 0x1ec8, 0xf7a8, 0x1e, 0xa2 } },
            { 0x8c, LimitCloudVisibility }, { 0x23, 0xfbd6 }, { 0x8c, RestoreCloudVisibility }
        },
        0x22
    },
    // 0x2094da14
    {
        {
            0x76, { 0x89, g_skyScenery.variables }, { 0x4c, 0x10, 0, 0, 0, 0x320, 0, 0xf7c6, 0x48, 0 },
            { 0x8c, SetCloudScale }, { 0x39, 0x50, 0x19b4, 0xffff },
            { 0x8d, { 0, 0, 0x18, 0x8000, 0x80, 0, 0x80 }, "cloud2  .r8 " },
            { 0x8c, SelectUpperCloudTexture }, { 0x39, 0x24, 0x348, 0xffff }
        },
        { { 0x89, g_skyScenery.variables }, { 0x4d, 0x1ec8, 0xf7a6, 0x1e, 0 } },
        { 0x23, 0xfb64 }, { 0x8c, DrawUpperCloudTexture }, 0x22,
        { 0x23, 0x84 }, { 0x8c, DrawUpperCloudLayer },
        {
            {
                0x22, { 0x89, g_skyScenery.variables }, { 0x4c, 0x10, 0, 0, 0, 0x320, 0, 0xf7c6, 0x48, 0 },
                { 0x8c, SetCloudScale }, { 0x39, 0xfee4, 0x19b4, 0xffff },
                { 0x8d, { 0, 0, 0x18, 0x8000, 0x80, 0, 0x80 }, "cloud2  .r8 " },
                { 0x8c, SelectUpperCloudTexture }, { 0x39, 0xfeb8, 0x348, 0xffff }
            },
            { { 0x89, g_skyScenery.variables }, { 0x4d, 0x1ec8, 0xf7a8, 0x1e, 0xa2 } },
            { 0x8c, LimitCloudVisibility }, { 0x23, 0xfb04 }, { 0x8c, RestoreCloudVisibility }
        },
        0x22
    },
    // 0x2094db08
    {
        0x76, { 0x8c, ClearRenderBias }, { 0x8c, SetCloudScale },
        {
            0x39, 0x6c, 0x19ba, 0xffff, 0x50, 0x69a7, 0x30, 0x7fff,
            9, 0x12, 1, 0x13, 2, 0x13, 4, 0x13,
            3, 12, 9, 0x12, 1, 0x13, 3, 0x13,
            5, 0x13, 7, 12, 9, 0x12, 2, 0x13,
            4, 0x13, 6, 0x13, 8, 12, 0x14, 0x69a0,
            5, 15, 3, 0x10, 4, 0x10, 6, 0x10,
            5, 8
        },
        { 0x8c, RestoreRenderBias }, 0x22,
        {
            0x14, 0x69a0, 0x30, 0x7fff, 5, 15, 1, 0x10,
            2, 0x10, 6, 0x10, 5, 8
        },
        { 0x8c, RestoreRenderBias }, 0x22
    },
    // 0x2094dba6
    {
        0x76, { 0x89, g_skyScenery.variables },
        {
            0x3a, 0xf8b4, 0, 0x7fff, 0, 0xfb5a, 0x48, 0,
            0x26, 0x37e, 0, 0x26, 0x382, 0, 0x26, 0x386,
            0, 0x26, 0x37c, 0, 0x26, 0x380, 0, 0x26,
            0x384, 0, 0x4f, 0x9e0, 0x9e4
        },
        { 0x8c, ClearRenderBias }, { 0x23, 0xf680, 0x23, 0xf840 }, { 0x8c, RestoreRenderBias }, 0x22
    },
    // 0x2094dbfe
    {
      {
        { 0x89, g_skyScenery.variables, 0x4c, 0x39e, { 0, 0, 0 }, 0x200, { 0, 0xfd96 } },
        0x1a, 100, 4,
        { { 16383, 0, 16383 }, { -16383, 0, 16383 },
          { -16383, 0, -16383 }, { 16383, 0, -16383 } },
        0x52, 0xf004, 0x30, 0x7fff, 5, 15,
        { { 100, 16 }, { 101, 16 }, { 102, 16 }, { 103, 8 } },
        0x22
      },
      {
        { 0x89, g_skyScenery.variables, 0x4c, 0x34c, { 0, 0, 0 }, 0x200, { 0, 0xfd96 } },
        {
            { 0x24, 14, -628, 0, 0xfff, 13, 0x52, 0x1a,
              { 100, 6,
                { { 48, 0, 0 },
                  { 32, 0, 48 },
                  { -32, 0, 48 },
                  { -48, 0, 0 },
                  { -32, 0, -48 },
                  { 32, 0, -48 } },
                0x52, 0xf004, 0x30, 0x7fff, 5, 15,
                { { 100, 16 }, { 101, 16 }, { 102, 16 }, { 103, 16 }, { 104, 16 }, { 105, 8 } } } },
            { 0x24, 14, -628, 0, 0x1fff, 13, 0x52, 0x1a,
              { 100, 6,
                { { 208, 0, 0 },
                  { 192, 0, 48 },
                  { 128, 0, 48 },
                  { 112, 0, 0 },
                  { 128, 0, -48 },
                  { 192, 0, -48 } },
                0x52, 0xf004, 0x30, 0x3fff, 5, 15,
                { { 100, 16 }, { 101, 16 }, { 102, 16 }, { 103, 16 }, { 104, 16 }, { 105, 8 } } } },
            { 0x24, 14, -628, 0, 0x1fff, 13, 0x52, 0x1a,
              { 100, 6,
                { { 208, 0, 160 },
                  { 192, 0, 208 },
                  { 128, 0, 208 },
                  { 112, 0, 160 },
                  { 128, 0, 112 },
                  { 192, 0, 112 } },
                0x52, 0xf004, 0x30, 0x5fff, 5, 15,
                { { 100, 16 }, { 101, 16 }, { 102, 16 }, { 103, 16 }, { 104, 16 }, { 105, 8 } } } },
            { 0x24, 14, -628, 0, 0x3fff, 13, 0x52, 0x1a,
              { 100, 6,
                { { 48, 0, 160 },
                  { 32, 0, 208 },
                  { -32, 0, 208 },
                  { -48, 0, 160 },
                  { -32, 0, 112 },
                  { 32, 0, 112 } },
                0x52, 0xf004, 0x30, 0x1fff, 5, 15,
                { { 100, 16 }, { 101, 16 }, { 102, 16 }, { 103, 16 }, { 104, 16 }, { 105, 8 } } } },
            { 0x24, 14, -628, 0, 0x3fff, 13, 0x52, 0x1a,
              { 100, 6,
                { { -112, 0, 0 },
                  { -128, 0, 48 },
                  { -192, 0, 48 },
                  { -208, 0, 0 },
                  { -192, 0, -48 },
                  { -128, 0, -48 } },
                0x52, 0xf004, 0x30, 0x7fff, 5, 15,
                { { 100, 16 }, { 101, 16 }, { 102, 16 }, { 103, 16 }, { 104, 16 }, { 105, 8 } } } },
            { 0x24, 14, -628, 0, 0x3fff, 13, 0x52, 0x1a,
              { 100, 6,
                { { -112, 0, -160 },
                  { -128, 0, -112 },
                  { -192, 0, -112 },
                  { -208, 0, -160 },
                  { -192, 0, -208 },
                  { -128, 0, -208 } },
                0x52, 0xf004, 0x30, 0x3fff, 5, 15,
                { { 100, 16 }, { 101, 16 }, { 102, 16 }, { 103, 16 }, { 104, 16 }, { 105, 8 } } } },
            { 0x24, 14, -628, 0, 0x5fff, 13, 0x52, 0x1a,
              { 100, 6,
                { { 48, 0, -160 },
                  { 32, 0, -112 },
                  { -32, 0, -112 },
                  { -48, 0, -160 },
                  { -32, 0, -208 },
                  { 32, 0, -208 } },
                0x52, 0xf004, 0x30, 0x5fff, 5, 15,
                { { 100, 16 }, { 101, 16 }, { 102, 16 }, { 103, 16 }, { 104, 16 }, { 105, 8 } } } },
            { 0x24, 14, -628, 0, 0x5fff, 13, 0x52, 0x1a,
              { 100, 6,
                { { 208, 0, -160 },
                  { 192, 0, -112 },
                  { 128, 0, -112 },
                  { 112, 0, -160 },
                  { 128, 0, -208 },
                  { 192, 0, -208 } },
                0x52, 0xf004, 0x30, 0x1fff, 5, 15,
                { { 100, 16 }, { 101, 16 }, { 102, 16 }, { 103, 16 }, { 104, 16 }, { 105, 8 } } } },
            { 0x24, 14, -628, 0, 0x5fff, 13, 0x52, 0x1a,
              { 100, 6,
                { { -112, 0, 160 },
                  { -128, 0, 208 },
                  { -192, 0, 208 },
                  { -208, 0, 160 },
                  { -192, 0, 112 },
                  { -128, 0, 112 } },
                0x52, 0xf004, 0x30, 0x7fff, 5, 15,
                { { 100, 16 }, { 101, 16 }, { 102, 16 }, { 103, 16 }, { 104, 16 }, { 105, 8 } } } }
        },
        0x22
      }
    },
    // 0x2094dfa4
    {
        0x76, 0x14, 0x69b0,
        {
            0x39, 12, 0x286, 0xffff, 13, 0xaa, 0x39, 0x6c,
            0x340, 0xffff, 0x48, 0, 0x4c, 0x5e, 0, 0,
            0
        },
        0x200, { 0, 0x226a },
        { 0x8d, { 0, 0, 0x18, 0, 0, 0, 0 }, "synfarm .r8 " },
        { 0x89, g_skyScenery.variables },
        {
            0x4d, 0x1ec8, 0xf7a6, 0x1e, 1, 0x81, 1, 0x30,
            0x7fff, 5, 15, 9, 0x10, 10, 0x10, 8,
            0x10, 7, 8, 0x81, 0, 0x22
        },
        {
            0x39, 0x3a, 0x19ba, 0xffff, 0x50, 0x69b8, 0x30, 0x7fff,
            9, 0x12, 9, 0x13, 10, 0x13, 12, 0x13,
            11, 12, 5, 15, 11, 0x10, 12, 0x10,
            8, 0x10, 7, 8, 0x22, 0x30, 0x7fff, 5,
            15, 9, 0x10, 10, 0x10, 8, 0x10, 7,
            8, 0x22
        },
        0x19, "fs4     .pal", 0x22
    },
    // 0x2094e088
    0x4000,
    // 0x2094e08c
    {
        { 0x76, { 0x89, g_skyScenery.variables }, { 0x4c, 0x258, 0, 0x7fff, 0, 0x4000, 0, 0xf85a, 13, 0x1a8 } },
        { 0x76, { 0x89, g_skyScenery.variables }, { 0x4c, 0x23c, 0, 0x7fff, 0, 0x4000, 0, 0xf872, 13, 0x18c } },
        { 0x76, { 0x89, g_skyScenery.variables }, { 0x4c, 0x220, 0, 0x7fff, 0, 0x4000, 0, 0xf88a, 13, 0x170 } },
        { 0x76, { 0x89, g_skyScenery.variables }, { 0x4c, 0x204, 0, 0x7fff, 0, 0x4000, 0, 0xf8a2, 13, 0x154 } },
        { 0x76, { 0x89, g_skyScenery.variables }, { 0x4c, 0x1e8, 0, 0x7fff, 0, 0x4000, 0, 0xf8ba, 13, 0x138 } },
        { 0x76, { 0x89, g_skyScenery.variables }, { 0x4c, 0x1cc, 0, 0x7fff, 0, 0x4000, 0, 0xf8d2, 13, 0x11c } },
        { 0x76, { 0x89, g_skyScenery.variables }, { 0x4c, 0x1b0, 0, 0x7fff, 0, 0x4000, 0, 0xf8ea, 13, 0x100 } },
        { 0x76, { 0x89, g_skyScenery.variables }, { 0x4c, 0x194, 0, 0x7fff, 0, 0x4000, 0, 0xf902, 13, 0xe4 } },
        { 0x76, { 0x89, g_skyScenery.variables }, { 0x4c, 0x178, 0, 0x7fff, 0, 0x4000, 0, 0xf91a, 13, 0xc8 } },
        { 0x76, { 0x89, g_skyScenery.variables }, { 0x4c, 0x15c, 0, 0x7fff, 0, 0x4000, 0, 0xf932, 13, 0xac } },
        { 0x76, { 0x89, g_skyScenery.variables }, { 0x4c, 0x140, 0, 0x7fff, 0, 0x4000, 0, 0xf94a, 13, 0x90 } },
        { 0x76, { 0x89, g_skyScenery.variables }, { 0x4c, 0x124, 0, 0x7fff, 0, 0x4000, 0, 0xf962, 13, 0x74 } },
        { 0x76, { 0x89, g_skyScenery.variables }, { 0x4c, 0x108, 0, 0x7fff, 0, 0x4000, 0, 0xf97a, 13, 0x58 } },
        { 0x76, { 0x89, g_skyScenery.variables }, { 0x4c, 0xec, 0, 0x7fff, 0, 0x4000, 0, 0xf992, 13, 0x3c } },
        { 0x76, { 0x89, g_skyScenery.variables }, { 0x4c, 0xd0, 0, 0x7fff, 0, 0x4000, 0, 0xf9aa, 13, 0x20 } },
        { 0x76, { 0x89, g_skyScenery.variables }, { 0x4c, 0xb4, 0, 0x7fff, 0, 0x4000, 0, 0xf9c2, 13, 4 } }
    },
    // 0x2094e24c
    {
        { 0x8c, SetInsideCloudVisibility }, { 0x3b, 14, 0xfb84 }, { 0x8c, RestoreCloudVisibility }, 0x22,
        { 0x1a, 0, 4 },
        { { -40, 0, -40 }, { 40, 0, -40 }, { 40, 0, 0 }, { -40, 0, 0 } },
        { 0x8d, { 0, 0, 0x18, 0x8000, 0, 0, 0 }, "stormy  .r8 " },
        {
            0x1e, 1, 0x20, 4, 0, 0x7fff, 0, 0,
            0, 0, 0, 0xc7, 1, 0xff, 0xc7, 2,
            0xff, 0, 3, 0, 0, 0x20, 4, 0,
            0x8001, 0, 0, 0, 0, 0, 0xc7, 1,
            0xff, 0xc7, 2, 0xff, 0, 3, 0, 0,
            0x1e, 0, 0x22
        }
    },
    // 0x2094e2f2
    {
        { 0x76, { 0x89, g_skyScenery.variables }, { 0x4c, 0xfff2, 0, 0x7fff, 0, 0x4000, 0, 0xf9da }, { 0x8c, TestCumulusVisibility }, { 0x26, 0x1120, 1, 0x22 } },
        { 0x76, { 0x89, g_skyScenery.variables }, { 0x4c, 0xffcc, 0, 0x7fff, 0, 0x4000, 0, 0xf9f2 }, { 0x8c, TestCumulusVisibility }, { 0x26, 0x1122, 1, 0x22 } },
        { 0x76, { 0x89, g_skyScenery.variables }, { 0x4c, 0xffa6, 0, 0x7fff, 0, 0x4000, 0, 0xfa0a }, { 0x8c, TestCumulusVisibility }, { 0x26, 0x1124, 1, 0x22 } },
        { 0x76, { 0x89, g_skyScenery.variables }, { 0x4c, 0xff80, 0, 0x7fff, 0, 0x4000, 0, 0xfa22 }, { 0x8c, TestCumulusVisibility }, { 0x26, 0x1126, 1, 0x22 } },
        { 0x76, { 0x89, g_skyScenery.variables }, { 0x4c, 0xff5a, 0, 0x7fff, 0, 0x4000, 0, 0xfa3a }, { 0x8c, TestCumulusVisibility }, { 0x26, 0x1128, 1, 0x22 } },
        { 0x76, { 0x89, g_skyScenery.variables }, { 0x4c, 0xff34, 0, 0x7fff, 0, 0x4000, 0, 0xfa52 }, { 0x8c, TestCumulusVisibility }, { 0x26, 0x112a, 1, 0x22 } },
        { 0x76, { 0x89, g_skyScenery.variables }, { 0x4c, 0xff0e, 0, 0x7fff, 0, 0x4000, 0, 0xfa6a }, { 0x8c, TestCumulusVisibility }, { 0x26, 0x112c, 1, 0x22 } },
        { 0x76, { 0x89, g_skyScenery.variables }, { 0x4c, 0xfee8, 0, 0x7fff, 0, 0x4000, 0, 0xfa82 }, { 0x8c, TestCumulusVisibility }, { 0x26, 0x112e, 1, 0x22 } },
        { 0x76, { 0x89, g_skyScenery.variables }, { 0x4c, 0xfec2, 0, 0x7fff, 0, 0x4000, 0, 0xfa9a }, { 0x8c, TestCumulusVisibility }, { 0x26, 0x1130, 1, 0x22 } },
        { 0x76, { 0x89, g_skyScenery.variables }, { 0x4c, 0xfe9c, 0, 0x7fff, 0, 0x4000, 0, 0xfab2 }, { 0x8c, TestCumulusVisibility }, { 0x26, 0x1132, 1, 0x22 } },
        { 0x76, { 0x89, g_skyScenery.variables }, { 0x4c, 0xfe76, 0, 0x7fff, 0, 0x4000, 0, 0xfaca }, { 0x8c, TestCumulusVisibility }, { 0x26, 0x1134, 1, 0x22 } },
        { 0x76, { 0x89, g_skyScenery.variables }, { 0x4c, 0xfe50, 0, 0x7fff, 0, 0x4000, 0, 0xfae2 }, { 0x8c, TestCumulusVisibility }, { 0x26, 0x1136, 1, 0x22 } },
        { 0x76, { 0x89, g_skyScenery.variables }, { 0x4c, 0xfe2a, 0, 0x7fff, 0, 0x4000, 0, 0xfafa }, { 0x8c, TestCumulusVisibility }, { 0x26, 0x1138, 1, 0x22 } },
        { 0x76, { 0x89, g_skyScenery.variables }, { 0x4c, 0xfe04, 0, 0x7fff, 0, 0x4000, 0, 0xfb12 }, { 0x8c, TestCumulusVisibility }, { 0x26, 0x113a, 1, 0x22 } },
        { 0x76, { 0x89, g_skyScenery.variables }, { 0x4c, 0xfdde, 0, 0x7fff, 0, 0x4000, 0, 0xfb2a }, { 0x8c, TestCumulusVisibility }, { 0x26, 0x113c, 1, 0x22 } },
        { 0x76, { 0x89, g_skyScenery.variables }, { 0x4c, 0xfdb8, 0, 0x7fff, 0, 0x4000, 0, 0xfb42 }, { 0x8c, TestCumulusVisibility }, { 0x26, 0x113e, 1, 0x22 } }
    },
    // 0x2094e552
    { 0 }
};

// GLOBAL: MAIN 0x2094d1ee
CumulusScenery g_cumulusScenery[16] = {
    { &g_skyScenery.cumulusPositions[0], &g_skyScenery.cumulusDrawings[0] },
    { &g_skyScenery.cumulusPositions[1], &g_skyScenery.cumulusDrawings[1] },
    { &g_skyScenery.cumulusPositions[2], &g_skyScenery.cumulusDrawings[2] },
    { &g_skyScenery.cumulusPositions[3], &g_skyScenery.cumulusDrawings[3] },
    { &g_skyScenery.cumulusPositions[4], &g_skyScenery.cumulusDrawings[4] },
    { &g_skyScenery.cumulusPositions[5], &g_skyScenery.cumulusDrawings[5] },
    { &g_skyScenery.cumulusPositions[6], &g_skyScenery.cumulusDrawings[6] },
    { &g_skyScenery.cumulusPositions[7], &g_skyScenery.cumulusDrawings[7] },
    { &g_skyScenery.cumulusPositions[8], &g_skyScenery.cumulusDrawings[8] },
    { &g_skyScenery.cumulusPositions[9], &g_skyScenery.cumulusDrawings[9] },
    { &g_skyScenery.cumulusPositions[10], &g_skyScenery.cumulusDrawings[10] },
    { &g_skyScenery.cumulusPositions[11], &g_skyScenery.cumulusDrawings[11] },
    { &g_skyScenery.cumulusPositions[12], &g_skyScenery.cumulusDrawings[12] },
    { &g_skyScenery.cumulusPositions[13], &g_skyScenery.cumulusDrawings[13] },
    { &g_skyScenery.cumulusPositions[14], &g_skyScenery.cumulusDrawings[14] },
    { &g_skyScenery.cumulusPositions[15], &g_skyScenery.cumulusDrawings[15] }
};
