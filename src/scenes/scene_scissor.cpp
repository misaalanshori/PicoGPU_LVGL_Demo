// scene_scissor.cpp — Scene 9: Scissor Stack (PUSH_CLIP_RECT / POP_CLIP_RECT).
// Tests: PUSH_CLIP_RECT up to depth 8, POP_CLIP_RECT,
//        ERR_CLIP_STACK_OVERFLOW (9th push), ERR_CLIP_STACK_UNDERFLOW (pop empty).

#include "scenes.h"
#include <math.h>
#include <stdio.h>

void scene_scissor_init(void) {
    debug_log("=== SCENE 9: SCISSOR STACK ===");

    // Test underflow: pop on empty stack
    gpu_pop_clip_rect();
    uint8_t st = gpu_get_status();
    debug_log_gpu_error("pop empty scissor stack (expect CLIP_UDF)", st);

    // Test overflow: push 9 times
    for (int i = 0; i < 9; i++) {
        gpu_push_clip_rect(i*2, i*2, DISP_W - i*4, DISP_H - i*4);
    }
    st = gpu_get_status();
    debug_log_gpu_error("9th push (expect CLIP_OVF)", st);
    // Pop the 8 that succeeded
    for (int i = 0; i < 8; i++) gpu_pop_clip_rect();
    debug_log("Scissor error tests complete.");
}

void scene_scissor_update(void) {
    float t   = (float)(millis() % 5000) / 5000.0f;
    float ang = t * 2.0f * 3.14159f;

    // No scissor — fill whole background
    gpu_fill_screen(COL_GRAY_DARK);
    gpu_render_text(2, 2, 0, COL_CYAN, 1, "Scissor Stack: Nested Clip Rects");

    // Draw a colorful scene visible only through nested clips
    // Layer 0: outer clip (most of the screen)
    int16_t m1 = 10;
    gpu_push_clip_rect(m1, 16, DISP_W - m1*2, DISP_DRAW_H - 20);
    gpu_rect_filled(0, 0, DISP_W, DISP_H, rgb332(30, 0, 60)); // purple bg

    // Layer 1
    int16_t m2 = (int16_t)(m1 + 10 + (int16_t)(sinf(ang) * 8));
    gpu_push_clip_rect(m2, 26, DISP_W - m2*2, DISP_DRAW_H - 30 - m2/2);
    gpu_rect_filled(0, 0, DISP_W, DISP_H, rgb332(0, 30, 60)); // blue bg

    // Layer 2
    int16_t m3 = m2 + 12;
    gpu_push_clip_rect(m3, 36, DISP_W - m3*2, DISP_DRAW_H - 40 - m3/2);
    gpu_rect_filled(0, 0, DISP_W, DISP_H, rgb332(0, 60, 30)); // teal bg

    // Layer 3 — animated content visible only within deepest clip
    int16_t m4 = m3 + 12;
    gpu_push_clip_rect(m4, 46, DISP_W - m4*2, DISP_DRAW_H - 50 - m4/2);
    // Draw big shapes that extend outside — only inner clip shows
    gpu_circle_filled(DISP_W/2 + (int16_t)(cosf(ang)*60), DISP_H/2, 50, COL_ORANGE);
    gpu_circle_filled(DISP_W/2 + (int16_t)(sinf(ang)*60), DISP_H/2, 40, COL_CYAN);
    gpu_triangle_filled(0, 0, DISP_W, DISP_H/2, DISP_W/2, DISP_H, COL_YELLOW);
    gpu_render_text(m4+2, 56, 0, COL_WHITE, 1, "Depth 4");
    gpu_pop_clip_rect();

    gpu_render_text(m3+2, 46, 0, COL_GRAY_LIGHT, 1, "Depth 3");
    gpu_pop_clip_rect();

    gpu_render_text(m2+2, 36, 0, COL_GRAY_LIGHT, 1, "Depth 2");
    gpu_pop_clip_rect();

    gpu_render_text(m1+2, 26, 0, COL_GRAY_LIGHT, 1, "Depth 1");
    gpu_pop_clip_rect();

    // Draw clip rect borders for visualisation (no clipping active here)
    uint8_t bcolors[] = { COL_RED, COL_ORANGE, COL_YELLOW, COL_GREEN };
    int16_t ms[] = { m1, m2, m3, m4 };
    int16_t ys[] = { 16,  26,  36,  46 };
    for (int d = 0; d < 4; d++) {
        int16_t bm = ms[d];
        int16_t by2 = ys[d];
        gpu_rect(bm, by2, DISP_W - bm*2, DISP_DRAW_H - 20 - bm/2, 1, bcolors[d]);
    }

    // Stack depth info
    char buf[32];
    snprintf(buf, sizeof(buf), "Max depth tested: 8 (of 8)");
    gpu_render_text(2, DISP_DRAW_H - 16, 0, COL_GRAY_LIGHT, 1, buf);
}

void scene_scissor_exit(void) {
    // Ensure clean stack state
    for (int i = 0; i < 8; i++) gpu_pop_clip_rect();
}
