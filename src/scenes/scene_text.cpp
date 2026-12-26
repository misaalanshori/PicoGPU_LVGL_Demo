// scene_text.cpp — Scene 8: Text Rendering.
// Tests: RENDER_TEXT at all scales, GET_FONT_METADATA.

#include "scenes.h"
#include <stdio.h>

static uint16_t g_char_w = 0, g_char_h = 0, g_baseline = 0;
static bool     g_scalable = false;

void scene_text_init(void) {
    debug_log("=== SCENE 8: TEXT RENDERING ===");

    // Query font metadata for font 0 (built-in 8×8)
    uint8_t meta[7] = {};
    bool ok = gpu_query(GPU_OP_GET_FONT_METADATA,
                        (const uint8_t*)"\x00", 1, meta, 7);
    if (ok) {
        g_char_w   = (uint16_t)meta[0] | ((uint16_t)meta[1] << 8);
        g_char_h   = (uint16_t)meta[2] | ((uint16_t)meta[3] << 8);
        g_baseline = (uint16_t)meta[4] | ((uint16_t)meta[5] << 8);
        g_scalable = meta[6] != 0;
        debug_log("Font0 metadata: w=%u h=%u baseline=%u scalable=%s",
                  g_char_w, g_char_h, g_baseline, g_scalable ? "yes" : "no");
    } else {
        debug_log("GET_FONT_METADATA query failed!");
        g_char_w = 8; g_char_h = 8;
    }

    // Test invalid font ID — should return 0s and ERR_INVALID_PARAM
    uint8_t inv_meta[7] = {};
    gpu_query(GPU_OP_GET_FONT_METADATA, (const uint8_t*)"\x7F", 1, inv_meta, 7);
    uint8_t st = gpu_get_status();
    debug_log_gpu_error("invalid font_id query", st);
}

void scene_text_update(void) {
    uint32_t ms = millis();
    float t = (float)(ms % 3000) / 3000.0f;
    float p = sinf(t * 2.0f * 3.14159f) * 0.5f + 0.5f;

    gpu_fill_screen(rgb332(10, 10, 25));

    // Title
    gpu_render_text(2, 2, 0, COL_CYAN, 1, "Text Rendering + Font Metadata");

    // Font metadata readout
    char buf[64];
    snprintf(buf, sizeof(buf), "Font0: %ux%u baseline=%u scalable=%s",
             g_char_w, g_char_h, g_baseline, g_scalable ? "Y" : "N");
    gpu_render_text(2, 14, 0, COL_GRAY_LIGHT, 1, buf);

    // Scale 1
    gpu_render_text(2, 28, 0, COL_WHITE, 1, "Scale 1: The quick brown fox");

    // Scale 2
    gpu_render_text(2, 42, 0, COL_YELLOW, 2, "Scale 2: Hello!");

    // Scale 3
    gpu_render_text(2, 66, 0, COL_CYAN, 3, "Scl3!");

    // Scale 4
    gpu_render_text(2, 102, 0, COL_GREEN, 4, "S4!");

    // Animated color cycle text
    uint8_t anim_r = lerp_u8(255, 50,  p);
    uint8_t anim_g = lerp_u8(50,  255, p);
    uint8_t anim_b = lerp_u8(100, 200, p);
    uint8_t anim_col = rgb332(anim_r, anim_g, anim_b);
    gpu_render_text(2, 142, 0, anim_col, 2, "Animated color");

    // Text centering demo
    const char *centered = "Centered Text";
    int16_t tw = (int16_t)(strlen(centered) * g_char_w);
    int16_t tx = (DISP_W - tw) / 2;
    gpu_render_text(tx, 164, 0, COL_WHITE, 1, centered);
    // Show the centering guideline
    gpu_line(DISP_W/2, 162, DISP_W/2, 176, 1, COL_RED);

    // Text clipping demo
    gpu_render_text(2, 180, 0, COL_WHITE, 1, "Clip test:");
    gpu_push_clip_rect(90, 178, 80, 14);
    gpu_render_text(92, 180, 0, COL_ORANGE, 1, "Only visible inside clip box!");
    gpu_pop_clip_rect();
    gpu_rect(90, 178, 80, 14, 1, COL_ORANGE);

    // Number rendering test
    snprintf(buf, sizeof(buf), "Frame: %lu", (unsigned long)(ms / 16));
    gpu_render_text(2, 198, 0, COL_GRAY_LIGHT, 1, buf);
}

void scene_text_exit(void) {}
