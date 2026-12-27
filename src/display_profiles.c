#include "display_profiles.h"
#include "gpu_opcodes.h"
#include <stddef.h>

#define S1 GPU_BUFFERING_SINGLE
#define S2 GPU_BUFFERING_DOUBLE
#define SD GPU_BUFFERING_DEFERRED

const display_profile_t display_profiles[] = {
    /* 8bpp (256 colors) — widescreen default first */
    { GPU_PROFILE_848x480_SINGLE,          848,  480,  848,  480, 60,  8, S1,  47, true,  "848x480 8b",       "848x480@60, 256 col, 47 KB" },
    { GPU_PROFILE_640x360_SINGLE,          640,  360, 1280,  720, 60,  8, S1, 216, true,  "640x360 8b",       "1280x720@60 2x, 256 col, 216 KB" },
    { GPU_PROFILE_640x360_DOUBLE,          640,  360, 1280,  720, 60,  8, S2,  15, false, "640x360 8b 2x",    "1280x720@60 2x, 256 col, 2 buf, no sound" },
    { GPU_PROFILE_640x480_SINGLE,          640,  480,  640,  480, 60,  8, S1, 139, true,  "640x480 8b",       "640x480@60, 256 col, 139 KB" },
    { GPU_PROFILE_512x384_DOUBLE,          512,  384, 1024,  768, 60,  8, S2,  51, true,  "512x384 8b 2x",    "1024x768@60 2x, 256 col, 2 buf, 51 KB" },
    { GPU_PROFILE_400x300_DOUBLE,          400,  300,  800,  600, 60,  8, S2, 201, true,  "400x300 8b 2x",    "800x600@60 2x, 256 col, 2 buf, 201 KB" },
    { GPU_PROFILE_320x240_DOUBLE,          320,  240,  640,  480, 60,  8, S2, 289, true,  "320x240 8b 2x",    "640x480@60 2x, 256 col, 2 buf, 289 KB" },
    { GPU_PROFILE_320x180_DOUBLE,          320,  180, 1280,  720, 60,  8, S2, 331, true,  "320x180 8b 2x",    "1280x720@60 4x, 256 col, 2 buf, 331 KB" },
    { GPU_PROFILE_848x480_DEFERRED,        848,  480,  848,  480, 60,  8, SD,  39, true,  "848x480 8b Def",   "848x480@60, 256 col, deferred, 39 KB" },
    { GPU_PROFILE_640x360_DEFERRED,        640,  360, 1280,  720, 60,  8, SD, 208, true,  "640x360 8b Def",   "1280x720@60 2x, 256 col, deferred, 208 KB" },
    { GPU_PROFILE_640x480_DEFERRED,        640,  480,  640,  480, 60,  8, SD, 131, true,  "640x480 8b Def",   "640x480@60, 256 col, deferred, 131 KB" },

    /* 16bpp (65,536 colors) */
    { GPU_PROFILE_640x360_16BPP,           640,  360, 1280,  720, 60, 16, S1,  15, false, "640x360 16b",      "1280x720@60 2x, 65K col, 15 KB, no sound" },
    { GPU_PROFILE_512x384_16BPP,           512,  384, 1024,  768, 60, 16, S1,  51, true,  "512x384 16b",      "1024x768@60 2x, 65K col, 51 KB" },
    { GPU_PROFILE_480x270_16BPP,           480,  270, 1920, 1080, 30, 16, S1, 171, true,  "480x270 16b",      "1920x1080@30 4x, 65K col, 171 KB" },
    { GPU_PROFILE_424x240_16BPP,           424,  240,  848,  480, 60, 16, S2,  47, true,  "424x240 16b 2x",   "848x480@60 2x, 65K col, 2 buf, 47 KB" },
    { GPU_PROFILE_400x300_16BPP,           400,  300,  800,  600, 60, 16, S1, 201, true,  "400x300 16b",      "800x600@60 2x, 65K col, 201 KB" },
    { GPU_PROFILE_320x240_16BPP,           320,  240,  640,  480, 60, 16, S2, 139, true,  "320x240 16b 2x",   "640x480@60 2x, 65K col, 2 buf, 139 KB" },
    { GPU_PROFILE_320x180_16BPP,           320,  180, 1280,  720, 60, 16, S2, 216, true,  "320x180 16b 2x",   "1280x720@60 4x, 65K col, 2 buf, 216 KB" },
    { GPU_PROFILE_512x384_16BPP_DEFERRED,  512,  384, 1024,  768, 60, 16, SD,  43, true,  "512x384 16b Def",  "1024x768@60 2x, 65K col, deferred, 43 KB" },

    /* 4bpp (16 colors) */
    { GPU_PROFILE_1280x720_4BPP,          1280,  720, 1280,  720, 60,  4, S1,  12, false, "1280x720 4b",      "1280x720@60, 16 col, 12 KB, no sound" },
    { GPU_PROFILE_1024x768_4BPP,          1024,  768, 1024,  768, 60,  4, S1,  43, true,  "1024x768 4b",      "1024x768@60, 16 col, 43 KB" },
    { GPU_PROFILE_800x600_4BPP,            800,  600,  800,  600, 60,  4, S1, 191, true,  "800x600 4b",       "800x600@60, 16 col, 191 KB" },
    { GPU_PROFILE_640x480_4BPP,            640,  480,  640,  480, 60,  4, S2, 139, true,  "640x480 4b 2x",    "640x480@60, 16 col, 2 buf, 139 KB" },

    /* 2bpp (4 colors) */
    { GPU_PROFILE_1680x1050_2BPP,         1680, 1050, 1680, 1050, 60,  2, S1,  27, false, "1680x1050 2b",     "1680x1050@60, 4 col, 27 KB, no sound" },
    { GPU_PROFILE_1600x900_2BPP,          1600,  900, 1600,  900, 60,  2, S1,  61, true,  "1600x900 2b",      "1600x900@60, 4 col, 61 KB" },
    { GPU_PROFILE_1280x720_2BPP,          1280,  720, 1280,  720, 60,  2, S1, 201, true,  "1280x720 2b",      "1280x720@60, 4 col, 201 KB" },
    { GPU_PROFILE_1280x720_2BPP_DOUBLE,   1280,  720, 1280,  720, 60,  2, S2,  12, false, "1280x720 2b 2x",   "1280x720@60, 4 col, 2 buf, no sound" },
    { GPU_PROFILE_1024x768_2BPP,          1024,  768, 1024,  768, 60,  2, S2,  43, true,  "1024x768 2b 2x",   "1024x768@60, 4 col, 2 buf, 43 KB" },

    /* 1bpp (2 colors, B&W) */
    { GPU_PROFILE_2560x1440_1BPP,         2560, 1440, 2560, 1440, 30,  1, S1,  13, false, "2560x1440 1b",     "2560x1440@30, B&W, 13 KB, no sound" },
    { GPU_PROFILE_1920x1080_1BPP,         1920, 1080, 1920, 1080, 60,  1, S1, 166, true,  "1920x1080 1b",     "1920x1080@60, B&W, 166 KB" },
    { GPU_PROFILE_1920x1080_1BPP_30HZ,    1920, 1080, 1920, 1080, 30,  1, S1, 166, true,  "1920x1080 1b 30",  "1920x1080@30, B&W, 166 KB" },
    { GPU_PROFILE_1280x720_1BPP,          1280,  720, 1280,  720, 60,  1, S2, 201, true,  "1280x720 1b 2x",   "1280x720@60, B&W, 2 buf, 201 KB" },
};

const int display_profile_count = (int)(sizeof display_profiles / sizeof display_profiles[0]);

const display_profile_t *display_profile_find(uint8_t id) {
    for (int i = 0; i < display_profile_count; i++) {
        if (display_profiles[i].id == id) return &display_profiles[i];
    }
    return NULL;
}

int display_profile_index(uint8_t id) {
    for (int i = 0; i < display_profile_count; i++) {
        if (display_profiles[i].id == id) return i;
    }
    return 0;
}

/* 16-color RGB565 palette covering both dark & light UI themes plus primary icon hues. */
static const uint16_t palette_4bpp[16] = {
    0x0000, /* black */
    0x0008, /* #000040 dark bg / light text */
    0x2108, /* #202040 dark card */
    0x4210, /* #404080 dark selected / track */
    0xA518, /* #A0A0C0 dark muted */
    0x6310, /* #606080 light muted */
    0xC618, /* #C0C0C0 light bg / track */
    0xFFFF, /* #FFFFFF white */
    0xFE00, /* #FFC000 dark accent */
    0xE300, /* #E06000 light accent */
    0xFF10, /* #FFE080 light selected */
    0xC100, /* #C02000 red */
    0x2500, /* #20A000 green */
    0x0410, /* #008080 teal */
    0x0418, /* #0080C0 blue */
    0x8218, /* #8040C0 purple */
};

/* 4-color palettes tuned so bg, cards, muted text and active text/accent stay distinct. */
static const uint16_t palette_2bpp_dark[4]  = { 0x0008, 0x2108, 0x94D8, 0xFFFF };
static const uint16_t palette_2bpp_light[4] = { 0x0008, 0x6310, 0xC618, 0xFFFF };

const uint16_t *display_palette_for(uint8_t bits, bool dark, uint8_t *pixel_format, uint16_t *count) {
    if (bits == 4) {
        if (pixel_format) *pixel_format = GPU_PIXEL_FORMAT_INDEX4;
        if (count) *count = 16;
        return palette_4bpp;
    }
    if (bits == 2) {
        if (pixel_format) *pixel_format = GPU_PIXEL_FORMAT_INDEX2;
        if (count) *count = 4;
        return dark ? palette_2bpp_dark : palette_2bpp_light;
    }
    if (pixel_format) *pixel_format = 0;
    if (count) *count = 0;
    return NULL;
}
