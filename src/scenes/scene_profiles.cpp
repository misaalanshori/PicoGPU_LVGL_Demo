// scene_profiles.cpp — Scene 1: Profile Parade.
// Tests: SYSTEM_CONFIG with every profile ID, SET_PIXEL_FORMAT for each bpp class.
// After the parade, re-initialises back to the standard 320×240 double-buffer profile.

#include "scenes.h"
#include <stdio.h>

struct ProfileInfo {
    uint8_t     id;
    const char *name;
    uint16_t    w, h;
    uint8_t     fmt;
    const char *fmt_name;
    uint8_t     fill_color_lo;   // low byte of fill color for this bpp
    uint16_t    fill_color;      // full color word
    uint16_t    text_color;
};

static const ProfileInfo k_profiles[] = {
    { GPU_PROFILE_320x240_DOUBLE, "320x240 DBL 8bpp",  320, 240,
      GPU_PIXEL_FORMAT_RGB332,  "RGB332",
      rgb332(20,30,80),  rgb332(20,30,80),  rgb332(255,255,255) },
    { GPU_PROFILE_640x480_SINGLE, "640x480 SGL 8bpp",  640, 480,
      GPU_PIXEL_FORMAT_MONO8,   "MONO8",
      150,               150,               200 },
    { GPU_PROFILE_320x180_DOUBLE, "320x180 DBL 8bpp",  320, 180,
      GPU_PIXEL_FORMAT_RGB332,  "RGB332",
      rgb332(60,10,10),  rgb332(60,10,10),  rgb332(255,200,50) },
    { GPU_PROFILE_640x360_SINGLE, "640x360 SGL 8bpp",  640, 360,
      GPU_PIXEL_FORMAT_RGB332,  "RGB332",
      rgb332(10,50,10),  rgb332(10,50,10),  rgb332(255,255,255) },
};

// 16bpp profiles (only attempt if GPU_CAP_RGB565)
static const ProfileInfo k_profiles_16bpp[] = {
    { GPU_PROFILE_320x240_16BPP, "320x240 DBL 16bpp", 320, 240,
      GPU_PIXEL_FORMAT_RGB565,  "RGB565",
      0, rgb565(20,0,80),   rgb565(255,255,255) },
    { GPU_PROFILE_320x180_16BPP, "320x180 DBL 16bpp", 320, 180,
      GPU_PIXEL_FORMAT_RGB565,  "RGB565",
      0, rgb565(80,20,0),   rgb565(255,255,200) },
};

static uint32_t g_caps = 0;
static int      g_pidx = 0;
static uint32_t g_entry_ms = 0;
static uint32_t g_vram_free_kb = 0;
static int      g_draws_left = 0;

static const ProfileInfo &current_profile(void) {
    return g_pidx < 4 ? k_profiles[g_pidx] : k_profiles_16bpp[g_pidx - 4];
}

static void init_profile(const ProfileInfo &p);

// =============================================================================
void scene_profiles_init(void) {
    debug_log("=== SCENE 1: PROFILE PARADE ===");
    g_caps    = g_boot_caps;  // use cached value from boot — no re-query after profile switches
    g_pidx    = 0;
    init_profile(current_profile());
    g_entry_ms = millis();
}

// =============================================================================
static void init_profile(const ProfileInfo &p) {
    debug_log("Switching to profile 0x%02X: %s", p.id, p.name);
    scene_profile(p.id, false);
    gpu_set_pixel_format(p.fmt);
    gpu_enable_frame_stats(true);

    uint8_t st = gpu_get_status();
    debug_log_gpu_error("profile switch", st);
    g_vram_free_kb = gpu_get_vram_free() / 1024;
    debug_overlay_set_display(p.w, p.h, p.fmt == GPU_PIXEL_FORMAT_RGB565, true);
    g_draws_left = 2;
}

// Info screen. Drawn twice after a switch: once for each buffer of the
// double-buffered profiles. The others show every step of a redraw, so drawing
// it in every frame would flicker.
static void draw_profile(const ProfileInfo &p) {
    gpu_fill_screen(p.fill_color);

    char buf[64];
    snprintf(buf, sizeof(buf), "Profile 0x%02X", p.id);
    gpu_render_text(8, 10, 0, p.text_color, 2, buf);
    gpu_render_text(8, 36, 0, p.text_color, 1, p.name);

    snprintf(buf, sizeof(buf), "Res: %ux%u   Fmt: %s", p.w, p.h, p.fmt_name);
    gpu_render_text(8, 50, 0, p.text_color, 1, buf);

    snprintf(buf, sizeof(buf), "VRAM: %luKB free",
             (unsigned long)g_vram_free_kb);
    gpu_render_text(8, 62, 0, p.text_color, 1, buf);

    // Simple test pattern — concentric rectangles
    uint16_t cw = (uint16_t)(p.w / 2);
    uint16_t ch = (uint16_t)((p.h < DISP_STATUS_BAR_H + 80 ? p.h : p.h - DISP_STATUS_BAR_H) / 2);
    if (ch < 100) ch = 100;  // below the text
    for (int i = 0; i < 5; i++) {
        uint8_t c8 = rgb332((uint8_t)(200 - i*30), (uint8_t)(100 + i*20), (uint8_t)(i*40));
        uint16_t c16 = rgb565((uint8_t)(200 - i*30), (uint8_t)(100 + i*20), (uint8_t)(i*40));
        uint16_t col = (p.fmt == GPU_PIXEL_FORMAT_RGB565) ? c16 : (uint16_t)c8;
        int m = i * 10;
        gpu_rect(cw - 40 + m, ch - 20 + m, 80 - m*2, 40 - m*2, 2, col);
    }
}

// =============================================================================
void scene_profiles_update(void) {
    // Advance profile every 4500ms:
    //   ~2000ms for monitor to resync after DVI restarts on SYSTEM_CONFIG
    //   ~2500ms of actual visible display time per profile
    uint32_t elapsed = millis() - g_entry_ms;
    int total_profiles = 4 + ((g_caps & GPU_CAP_RGB565) ? 2 : 0);
    int desired_pidx = (int)(elapsed / 4500) % total_profiles;

    // Each profile gets 4500ms:
    //   ~2000ms monitor resync after DVI restart from SYSTEM_CONFIG
    //   ~2500ms visible display time
    if (desired_pidx != g_pidx) {
        g_pidx = desired_pidx;
        init_profile(current_profile());
    }
    if (g_draws_left > 0) {
        g_draws_left--;
        draw_profile(current_profile());
    }
}

// =============================================================================
void scene_profiles_exit(void) {}
