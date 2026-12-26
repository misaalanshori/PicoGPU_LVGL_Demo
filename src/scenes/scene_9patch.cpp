// scene_9patch.cpp — Scene 7: 9-Patch panels and CAPTURE_REGION_TO_VRAM.
// Tests: DRAW_9PATCH, CAPTURE_REGION_TO_VRAM.

#include "scenes.h"
#include "asset_sprites.h"
#include <math.h>
#include <stdio.h>

static uint32_t g_patch_vram   = 0;
static uint32_t g_capture_vram = 0;
static bool     g_captured     = false;
static const uint16_t CAPTURE_W = 80, CAPTURE_H = 40;

void scene_9patch_init(void) {
    debug_log("=== SCENE 7: 9-PATCH + CAPTURE ===");
    g_captured = false;
    gpu_set_chroma_key(COL_TRANSPARENT_8BPP);
    gpu_enable_transparency(true);

    // Upload 9-patch border sprite to VRAM
    g_patch_vram = gpu_get_vram_used();
    gpu_upload_vram(g_patch_vram, GPU_BLIT_RAW, spr_9patch, sizeof(spr_9patch));
    debug_log("9-patch VRAM offset: %lu", (unsigned long)g_patch_vram);

    // Reserve VRAM for a region capture
    g_capture_vram = gpu_get_vram_used();
    // Advance bump pointer manually for the captured region size
    // (UPLOAD_VRAM with zero count just advances pointer — use alloc_named instead)
    // We'll upload a dummy block to reserve space
    uint32_t cap_bytes = CAPTURE_W * CAPTURE_H; // 8bpp
    // Reserve by uploading zeroes — simple reservation pattern
    static uint8_t zero_buf[128] = {};
    uint32_t remaining = cap_bytes;
    uint32_t off = g_capture_vram;
    while (remaining > 0) {
        uint32_t chunk = remaining < sizeof(zero_buf) ? remaining : sizeof(zero_buf);
        gpu_upload_vram(off, GPU_BLIT_RAW, zero_buf, chunk);
        off += chunk;
        remaining -= chunk;
    }
    debug_log("Capture VRAM reserved: offset=%lu bytes=%lu",
              (unsigned long)g_capture_vram, (unsigned long)cap_bytes);

    uint8_t st = gpu_get_status();
    debug_log_gpu_error("9patch init", st);
}

void scene_9patch_update(void) {
    float t = (float)(millis() % 4000) / 4000.0f;
    float p = sinf(t * 2.0f * 3.14159f) * 0.5f + 0.5f;

    gpu_fill_screen(rgb332(15, 15, 35));
    gpu_render_text(4, 2, 0, COL_CYAN, 1, "9-Patch Panels + Capture Region");

    // ---- Draw several 9-patch panels at different sizes ----
    // Panel 1: small static
    gpu_draw_9patch(g_patch_vram,
                    SPRITE_9PATCH_W, SPRITE_9PATCH_H,
                    SPRITE_9PATCH_CORNER, SPRITE_9PATCH_CORNER,
                    4, 14, 80, 40);
    gpu_render_text(8, 28, 0, COL_WHITE, 1, "Panel A");

    // Panel 2: medium pulsing size
    uint16_t pw = (uint16_t)(90 + (uint16_t)(p * 50));
    uint16_t ph = (uint16_t)(34 + (uint16_t)(p * 20));
    gpu_draw_9patch(g_patch_vram,
                    SPRITE_9PATCH_W, SPRITE_9PATCH_H,
                    SPRITE_9PATCH_CORNER, SPRITE_9PATCH_CORNER,
                    100, 14, pw, ph);
    gpu_render_text(106, 28, 0, COL_WHITE, 1, "Panel B");

    // Panel 3: full-width banner
    gpu_draw_9patch(g_patch_vram,
                    SPRITE_9PATCH_W, SPRITE_9PATCH_H,
                    SPRITE_9PATCH_CORNER, SPRITE_9PATCH_CORNER,
                    4, 74, DISP_W - 8, 24);
    gpu_render_text(16, 82, 0, COL_YELLOW, 1, "Full-width 9-patch banner");

    // ---- CAPTURE_REGION_TO_VRAM demo ----
    gpu_render_text(4, 106, 0, COL_YELLOW, 1, "CAPTURE_REGION:");

    // Draw a complex region to capture
    gpu_rect_filled(4, 117, CAPTURE_W, CAPTURE_H, rgb332(20, 40, 80));
    gpu_circle_filled(4 + CAPTURE_W/2, 117 + CAPTURE_H/2, 16, COL_ORANGE);
    gpu_render_text(10, 123, 0, COL_WHITE, 1, "SOURCE");

    // Capture that region to VRAM (first time only)
    if (!g_captured) {
        gpu_capture_region(4, 117, CAPTURE_W, CAPTURE_H, g_capture_vram);
        uint8_t st = gpu_get_status();
        debug_log_gpu_error("capture_region", st);
        g_captured = true;
        debug_log("Region captured to VRAM offset %lu", (unsigned long)g_capture_vram);
    }

    // Replay captured region at two different positions
    gpu_render_text(4, 166, 0, COL_YELLOW, 1, "Replayed from VRAM:");
    gpu_draw_vram_sprite(4,   177, CAPTURE_W, CAPTURE_H, g_capture_vram, GPU_TRANSFORM_ROT_0, 0);
    gpu_draw_vram_sprite(90,  177, CAPTURE_W, CAPTURE_H, g_capture_vram, GPU_TRANSFORM_HFLIP,  0);
    gpu_draw_vram_sprite(176, 177, CAPTURE_W, CAPTURE_H, g_capture_vram, GPU_TRANSFORM_VFLIP,  0);
}

void scene_9patch_exit(void) {}
