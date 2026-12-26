// scene_te_sync.cpp — Scene 16: Single-Buffer Mode with TE (VBLANK) Synchronization.
// Tests: profile switch to single-buffer, TE pin interrupt, SWAP_BUFFERS_IMMEDIATE.
// Draws only during VBLANK window for tear-free single-buffer output.

#include "scenes.h"
#include <stdio.h>

// The driver counts the pulses on TE in an interrupt
static uint32_t g_first_vblank = 0, g_last_vblank = 0;
static float    g_anim_t       = 0;

void scene_te_sync_init(void) {
    debug_log("=== SCENE 16: TE SYNC (SINGLE BUFFER) ===");
    g_first_vblank = g_last_vblank = platform_video_frames();
    g_anim_t       = 0;

    // Switch to single-buffer profile for this scene
    debug_log("Switching to GPU_PROFILE_640x480_SINGLE for TE demo...");
    scene_profile(GPU_PROFILE_640x480_SINGLE, false);
    gpu_set_pixel_format(GPU_PIXEL_FORMAT_RGB332);
    gpu_enable_frame_stats(true);
    debug_overlay_set_display(640, 480, false);
    debug_log("Single-buffer profile active.");
}

void scene_te_sync_update(void) {
    // Wait for TE RISING (VBLANK start) — spin wait with timeout
    uint32_t wait_start = micros();
    while (platform_video_frames() == g_last_vblank) {
        if (micros() - wait_start > 50000) {
            // TE not firing — draw anyway (TE may not be wired)
            debug_log("TE timeout — drawing without sync");
            break;
        }
    }
    g_last_vblank = platform_video_frames();

    // ---- All drawing within VBLANK window (~1.4ms for 640x480@60) ----
    g_anim_t += 0.016f;
    float ang = g_anim_t;

    // Use 640x480 space for single-buffer profile
    const int16_t W = 640, H = 480;

    gpu_fill_screen(rgb332(5, 5, 20));

    // Title
    gpu_render_text(4, 4, 0, COL_CYAN, 1, "TE Sync: Single-Buffer VBLANK Drawing");
    char buf[64];
    snprintf(buf, sizeof(buf), "VBLANK count: %lu  Profile: 0x02 (640x480 SGL)",
             (unsigned long)(g_last_vblank - g_first_vblank));
    gpu_render_text(4, 14, 0, COL_GRAY_LIGHT, 1, buf);

    // Animated spirograph-like pattern
    for (int i = 0; i < 20; i++) {
        float a = ang + (float)i * 0.314f;
        float b = ang * 0.7f + (float)i * 0.5f;
        int16_t x0 = W/2 + (int16_t)(cosf(a) * 120 + cosf(b) * 60);
        int16_t y0 = H/2 + (int16_t)(sinf(a) * 80  + sinf(b) * 40);
        int16_t x1 = W/2 + (int16_t)(cosf(a + 0.3f) * 120 + cosf(b + 0.3f) * 60);
        int16_t y1 = H/2 + (int16_t)(sinf(a + 0.3f) * 80  + sinf(b + 0.3f) * 40);
        uint8_t col = rgb332((uint8_t)(sinf(a)*127+128),
                             (uint8_t)(sinf(b)*127+128),
                             (uint8_t)(cosf(a+b)*127+128));
        gpu_line(x0, y0, x1, y1, 2, col);
    }

    // Pulsing center circle
    int16_t cr = (int16_t)(30 + sinf(ang * 3) * 20);
    gpu_circle_filled(W/2, H/2, cr, rgb332(200, 100, 50));
    gpu_circle(W/2, H/2, cr + 8, 3, COL_WHITE);

    // TE timing info
    snprintf(buf, sizeof(buf), "Last TE: %lu us ago",
             (unsigned long)(micros() - platform_video_time_us()));
    gpu_render_text(4, H - 20, 0, COL_YELLOW, 1, buf);

    // In single-buffer mode, we use SWAP_BUFFERS_IMMEDIATE since we're
    // already inside the VBLANK window
    gpu_swap_buffers_immediate();
}

void scene_te_sync_exit(void) {}
