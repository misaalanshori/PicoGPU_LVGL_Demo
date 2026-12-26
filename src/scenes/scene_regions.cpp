// scene_regions.cpp — Scene 11: Region Operations.
// Tests: COPY_REGION (plain + wrap), SCROLL_SCREEN (wrap + clamp), REPLACE_COLOR.

#include "scenes.h"
#include <stdio.h>

// Sub-scene phases; all of them fit into the scene's 8 s
enum RegionPhase { PHASE_COPY, PHASE_COPY_WRAP, PHASE_SCROLL_CLAMP, PHASE_SCROLL_WRAP, PHASE_REPLACE, PHASE_COUNT };

static RegionPhase g_phase = PHASE_COPY;
static uint32_t    g_phase_start_ms = 0;

// Drawn every frame, since the picture alternates between two buffers
static void draw_test_pattern(void) {
    gpu_fill_screen(COL_BLACK);
    // Bold coloured stripes + text — distinctive enough to see when transformed
    for (int i = 0; i < 6; i++) {
        uint8_t cols[] = { COL_RED, COL_GREEN, COL_BLUE, COL_YELLOW, COL_CYAN, COL_MAGENTA };
        gpu_rect_filled(0, (int16_t)(i * 32), DISP_W, 32, cols[i % 6]);
    }
    gpu_render_text(10, 10,  0, COL_BLACK, 1, "REGION OPS TEST PATTERN");
    gpu_render_text(10, 42,  0, COL_BLACK, 1, "12345678901234567890");
    gpu_render_text(10, 74,  0, COL_WHITE, 1, "abcdefghijklmnopqrst");
    gpu_render_text(10, 106, 0, COL_BLACK, 1, "COPY / SCROLL / REPLACE");
}

void scene_regions_init(void) {
    debug_log("=== SCENE 11: REGION OPS ===");
    g_phase = PHASE_COPY;
    g_phase_start_ms = millis();
}

void scene_regions_update(void) {
    uint32_t now = millis();
    uint32_t phase_elapsed = now - g_phase_start_ms;

    if (phase_elapsed > 1600) {
        g_phase = (RegionPhase)((g_phase + 1) % PHASE_COUNT);
        g_phase_start_ms = now;
        debug_log("Region phase -> %u", (unsigned)g_phase);
    }

    switch (g_phase) {
    case PHASE_COPY: {
        draw_test_pattern();
        gpu_render_text(2, DISP_DRAW_H - 18, 0, COL_WHITE, 1, "COPY_REGION (flags=NONE)");
        // Copy top quarter to bottom-right quadrant
        gpu_copy_region(0, 16, DISP_W/2, 80, DISP_W/2, DISP_DRAW_H/2, GPU_REGION_FLAGS_NONE);
        // Draw border around copied region
        gpu_rect(DISP_W/2, DISP_DRAW_H/2, DISP_W/2, 80, 2, COL_WHITE);
        break;
    }
    case PHASE_COPY_WRAP: {
        draw_test_pattern();
        gpu_render_text(2, DISP_DRAW_H - 18, 0, COL_WHITE, 1, "COPY_REGION (wrap, over the left edge)");
        // The part beyond the left edge comes back in on the right
        gpu_copy_region(0, 32, 160, 64, -60, 120, GPU_REGION_FLAGS_WRAP);
        gpu_rect(-2, 118, 104, 68, 2, COL_WHITE);
        gpu_rect(DISP_W - 62, 118, 64, 68, 2, COL_WHITE);
        break;
    }
    case PHASE_SCROLL_CLAMP: {
        draw_test_pattern();
        gpu_render_text(2, DISP_DRAW_H - 18, 0, COL_WHITE, 1, "SCROLL_SCREEN (clamp, dx=40, dy=20)");
        gpu_scroll_screen(40, 20, GPU_SCROLL_CLAMP, COL_GRAY_DARK);
        break;
    }
    case PHASE_SCROLL_WRAP: {
        draw_test_pattern();
        gpu_render_text(2, DISP_DRAW_H - 18, 0, COL_WHITE, 1, "SCROLL_SCREEN (wrap, dx=60, dy=-30)");
        gpu_scroll_screen(60, -30, GPU_SCROLL_WRAP, 0);
        break;
    }
    case PHASE_REPLACE: {
        draw_test_pattern();
        gpu_render_text(2, DISP_DRAW_H - 18, 0, COL_WHITE, 1, "REPLACE_COLOR: RED -> ORANGE");
        // Replace the red stripes with orange
        gpu_replace_color(COL_RED,  COL_ORANGE);
        // And green with teal
        gpu_replace_color(COL_GREEN, COL_TEAL);
        break;
    }
    default: break;
    }
}

void scene_regions_exit(void) {}
