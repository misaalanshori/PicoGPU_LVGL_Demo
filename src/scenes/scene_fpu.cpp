// scene_fpu.cpp — Scene 5: FPU Primitives Showcase.
// Tests: BEZIER_QUAD, BEZIER_CUBIC, GRADIENT_RECT, TRIANGLE_GRADIENT (Gouraud).
// Also tests capability check — gracefully falls back if FPU not available.

#include "scenes.h"
#include <math.h>
#include <stdio.h>

static bool g_has_fpu = false;

void scene_fpu_init(void) {
    debug_log("=== SCENE 5: FPU PRIMITIVES ===");
    g_has_fpu = (g_boot_caps & GPU_CAP_FPU_PRIMITIVES) != 0;  // cached at boot
    debug_log("FPU Primitives available: %s", g_has_fpu ? "YES" : "NO");
}

void scene_fpu_update(void) {
    float t = (float)(millis() % 5000) / 5000.0f;
    float ang = t * 2.0f * 3.14159f;

    gpu_fill_screen(COL_BLACK);

    if (!g_has_fpu) {
        gpu_render_text(10, 80, 0, COL_ORANGE, 2, "FPU UNAVAILABLE");
        gpu_render_text(10, 110, 0, COL_WHITE, 1, "This build lacks FPU primitives.");
        gpu_render_text(10, 124, 0, COL_WHITE, 1, "RP2350 with FEATURE_FPU_PRIMITIVES");
        gpu_render_text(10, 138, 0, COL_WHITE, 1, "required.");
        return;
    }

    // Title
    gpu_render_text(4, 2, 0, COL_CYAN, 1, "FPU: Bezier + Gradient + Gouraud");

    // ---- GRADIENT_RECT (top band) ----
    gpu_render_text(4, 14, 0, COL_WHITE, 1, "Gradient:");
    uint16_t c0 = rgb332((uint8_t)(sinf(ang)*127+128), 0, 200);
    uint16_t c1 = rgb332(200, (uint8_t)(cosf(ang)*127+128), 0);
    gpu_gradient_rect(84, 12, 230, 18, c0, c1, GPU_GRADIENT_HORIZONTAL);
    uint16_t c2 = rgb332(0, 200, (uint8_t)(sinf(ang+1.0f)*127+128));
    uint16_t c3 = rgb332((uint8_t)(cosf(ang)*127+128), 0, 200);
    gpu_gradient_rect(84, 32, 230, 18, c2, c3, GPU_GRADIENT_VERTICAL);

    // ---- BEZIER_QUAD (animated Lissajous-ish curves) ----
    gpu_render_text(4, 55, 0, COL_WHITE, 1, "Bezier Quad:");
    for (int i = 0; i < 6; i++) {
        float phase = ang + (float)i * 0.5f;
        int16_t x0 = (int16_t)(60  + cosf(phase) * 50);
        int16_t y0 = (int16_t)(100 + sinf(phase) * 28);
        int16_t cx = (int16_t)(160 + sinf(phase * 1.3f) * 60);
        int16_t cy = (int16_t)(100 + cosf(phase * 0.7f) * 28);
        int16_t x1 = (int16_t)(260 - cosf(phase) * 50);
        int16_t y1 = (int16_t)(100 - sinf(phase) * 28);
        uint8_t col = rgb332((uint8_t)(i * 40), (uint8_t)(200 - i*30), (uint8_t)(100 + i*20));
        gpu_bezier_quad(x0, y0, cx, cy, x1, y1, 24, col);
    }

    // ---- BEZIER_CUBIC (flowing S-curve) ----
    gpu_render_text(4, 136, 0, COL_WHITE, 1, "Bezier Cubic:");
    for (int i = 0; i < 4; i++) {
        float ph = ang + (float)i * 0.8f;
        int16_t x0  = 10;
        int16_t y0  = (int16_t)(155 + sinf(ph) * 18);
        int16_t cx0 = 90;
        int16_t cy0 = (int16_t)(155 - cosf(ph) * 30);
        int16_t cx1 = 210;
        int16_t cy1 = (int16_t)(155 + cosf(ph) * 30);
        int16_t x1  = 310;
        int16_t y1  = (int16_t)(155 - sinf(ph) * 18);
        uint8_t col = rgb332((uint8_t)(230 - i*50), (uint8_t)(i*50), (uint8_t)(100 + i*40));
        gpu_bezier_cubic(x0, y0, cx0, cy0, cx1, cy1, x1, y1, 32, col);
    }

    // ---- TRIANGLE_GRADIENT (Gouraud) — spinning colour wheel ----
    gpu_render_text(4, 178, 0, COL_WHITE, 1, "Gouraud Triangle:");
    int16_t gx = 160, gy = 205, gr = 22;
    for (int seg = 0; seg < 6; seg++) {
        float a0 = ang + (float)seg * (2.0f * 3.14159f / 6.0f);
        float a1 = ang + (float)(seg + 1) * (2.0f * 3.14159f / 6.0f);
        int16_t x0 = gx + (int16_t)(cosf(a0) * gr);
        int16_t y0 = gy + (int16_t)(sinf(a0) * gr);
        int16_t x1 = gx + (int16_t)(cosf(a1) * gr);
        int16_t y1 = gy + (int16_t)(sinf(a1) * gr);
        uint8_t c0 = rgb332((uint8_t)(sinf(a0)*127+128), (uint8_t)(sinf(a0+2.1f)*127+128), (uint8_t)(cosf(a0)*127+128));
        uint8_t c1 = rgb332((uint8_t)(sinf(a1)*127+128), (uint8_t)(sinf(a1+2.1f)*127+128), (uint8_t)(cosf(a1)*127+128));
        gpu_triangle_gradient(gx, gy, COL_WHITE, x0, y0, c0, x1, y1, c1);
    }

    // Also verify error is OK after FPU ops
    uint8_t st = gpu_get_status();
    if (st != GPU_ERR_OK) {
        debug_log_gpu_error("FPU scene", st);
    }
}

void scene_fpu_exit(void) {}
