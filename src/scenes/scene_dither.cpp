// scene_dither.cpp — Scene 2: Dithering showcase.
// Tests: SET_DITHER_MODE (NONE=0, BAYER2=1, BAYER4=2)
// Shows three side-by-side vertical gradient strips with different dither modes.

#include "scenes.h"

void scene_dither_init(void) {
    debug_log("=== SCENE 2: DITHER SHOWCASE ===");
}

// The same gradient in every column. Dithering acts where the GPU rounds a
// colour to the 256 of RGB332, so the GPU has to compute the gradient.
static void draw_gradient_column(int16_t x, int16_t w, uint8_t dither_mode, const char *name) {
    gpu_set_dither_mode(dither_mode);
    gpu_gradient_rect(x, 16, w, DISP_DRAW_H - 32, rgb332(0, 0, 90), rgb332(255, 220, 0), GPU_GRADIENT_VERTICAL);
    gpu_set_dither_mode(0x00);
    gpu_render_text(x + 2, DISP_DRAW_H - 12, 0, COL_WHITE, 1, name);
}

// Drawn every frame: the picture alternates between two buffers
void scene_dither_update(void) {
    const int16_t col_w = (DISP_W - 8) / 3;
    gpu_fill_screen(COL_BLACK);
    gpu_render_text(4, 4, 0, COL_WHITE, 1, "Dithering: NONE vs BAYER2 vs BAYER4");
    draw_gradient_column(2,                   col_w, 0x00, "NONE");
    draw_gradient_column(2 + (col_w + 2),     col_w, 0x01, "BAYER2");
    draw_gradient_column(2 + (col_w + 2) * 2, col_w, 0x02, "BAYER4");
}

void scene_dither_exit(void) {
    // Restore Bayer4 for subsequent scenes
    gpu_set_dither_mode(0x02);
}
