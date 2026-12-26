// scene_blend.cpp — Scene 3: Blend Modes.
// Tests: SET_BLEND_MODE (OVERWRITE=0, XOR=1, OR=2, AND=3)
// Draws a background checkerboard, then overlays animated circles in each mode.

#include "scenes.h"
#include <math.h>
#include <stdio.h>

static uint32_t g_tick = 0;

void scene_blend_init(void) {
    debug_log("=== SCENE 3: BLEND MODES ===");
    g_tick = 0;
}

static void draw_checkerboard(void) {
    // Alternating tiles for a good blend-mode base
    for (int row = 0; row < DISP_DRAW_H / 16 + 1; row++) {
        for (int col = 0; col < DISP_W / 16 + 1; col++) {
            uint8_t c = ((row + col) & 1) ? COL_GRAY_MID : COL_GRAY_DARK;
            gpu_rect_filled((int16_t)(col * 16), (int16_t)(row * 16), 16, 16, c);
        }
    }
}

void scene_blend_update(void) {
    g_tick++;
    float t = (float)(millis() % 4000) / 4000.0f;
    float angle = t * 2.0f * 3.14159f;

    int16_t quad_w = DISP_W / 2;
    int16_t quad_h = DISP_DRAW_H / 2;

    // Background
    gpu_fill_screen(COL_BLACK);
    gpu_set_dither_mode(0x00); // off for blend mode demo (blend + dither interaction)

    // Draw per-quadrant with different blend modes
    const struct { uint8_t mode; const char *name; int16_t ox, oy; } quads[4] = {
        { 0x00, "OVERWRITE", 0,       0       },
        { 0x01, "XOR",       quad_w,  0       },
        { 0x02, "OR",        0,       quad_h  },
        { 0x03, "AND",       quad_w,  quad_h  },
    };

    for (int q = 0; q < 4; q++) {
        int16_t bx = quads[q].ox;
        int16_t by = quads[q].oy;

        // Quad background (overwrite, always)
        gpu_set_blend_mode(0x00);
        for (int row = 0; row < quad_h / 8 + 1; row++) {
            for (int col = 0; col < quad_w / 8 + 1; col++) {
                uint8_t c = ((row + col) & 1) ? COL_GRAY_MID : COL_GRAY_DARK;
                gpu_rect_filled(bx + (int16_t)(col*8), by + (int16_t)(row*8), 8, 8, c);
            }
        }

        // Animated circle using the blend mode
        gpu_set_blend_mode(quads[q].mode);
        int16_t cx = bx + quad_w/2 + (int16_t)(cosf(angle) * 20);
        int16_t cy = by + quad_h/2 + (int16_t)(sinf(angle) * 14);
        gpu_circle_filled(cx, cy, 22, COL_RED);
        gpu_circle_filled(cx + 16, cy + 12, 18, COL_GREEN);
        gpu_circle_filled(cx - 16, cy + 12, 18, COL_BLUE);

        // Label (overwrite so it's always readable)
        gpu_set_blend_mode(0x00);
        gpu_render_text(bx + 2, by + 2, 0, COL_WHITE, 1, quads[q].name);

        // Quad border
        gpu_rect(bx, by, quad_w, quad_h, 1, COL_GRAY_LIGHT);
    }

    // Restore defaults
    gpu_set_blend_mode(0x00);
    gpu_set_dither_mode(0x02);
}

void scene_blend_exit(void) {
    gpu_set_blend_mode(0x00);
    gpu_set_dither_mode(0x02);
}
