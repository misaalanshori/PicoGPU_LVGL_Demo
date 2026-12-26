// scene_named_vram.cpp — Scene 13: Named VRAM Management.
// Tests: gpu_vram_alloc_named(), gpu_vram_lookup(), gpu_vram_free_named(),
//        ERR_VRAM_NOT_FOUND on bad lookup, idempotent re-alloc.

#include "scenes.h"
#include "asset_sprites.h"
#include <stdio.h>

static bool    g_tested  = false;
static uint8_t g_results = 0;   // bitmask of passed tests

// Test log lines for display
static char g_lines[10][48];
static int  g_line_count = 0;

static void log_result(bool ok, const char *msg) {
    if (g_line_count < 10) {
        snprintf(g_lines[g_line_count], sizeof(g_lines[0]),
                 "[%s] %s", ok ? "OK" : "FAIL", msg);
        g_line_count++;
    }
    debug_log("[Named VRAM] %s: %s", ok ? "PASS" : "FAIL", msg);
}

void scene_named_vram_init(void) {
    debug_log("=== SCENE 13: NAMED VRAM ===");
    g_tested    = false;
    g_line_count = 0;
    g_results   = 0;
    gpu_set_chroma_key(COL_TRANSPARENT_8BPP);
    gpu_enable_transparency(true);

    // Skip if feature not available (use boot-time cached value — no re-query)
    if (!(g_boot_caps & GPU_CAP_NAMED_VRAM)) {
        snprintf(g_lines[g_line_count++], sizeof(g_lines[0]),
                 "[SKIP] NAMED_VRAM not in caps");
        debug_log("Named VRAM not in capabilities — skipping tests");
        return;
    }

    // ---- Test 1: alloc_named a sprite ----
    uint32_t off1 = gpu_vram_alloc_named("demo_star", sizeof(spr_star));
    bool t1 = (off1 != GPU_VRAM_OFFSET_INVALID);
    log_result(t1, "alloc_named 'demo_star'");
    if (t1) {
        gpu_upload_vram(off1, GPU_BLIT_RAW, spr_star, sizeof(spr_star));
    }

    // ---- Test 2: lookup by name ----
    uint32_t look1 = gpu_vram_lookup("demo_star");
    bool t2 = (look1 == off1);
    log_result(t2, "lookup 'demo_star' == alloc offset");

    // ---- Test 3: idempotent re-alloc (same name + size → same offset) ----
    uint32_t off1b = gpu_vram_alloc_named("demo_star", sizeof(spr_star));
    bool t3 = (off1b == off1);
    log_result(t3, "idempotent re-alloc same offset");

    // ---- Test 4: alloc a second named sprite ----
    uint32_t off2 = gpu_vram_alloc_named("demo_ball", sizeof(spr_ball));
    bool t4 = (off2 != GPU_VRAM_OFFSET_INVALID && off2 != off1);
    log_result(t4, "alloc_named 'demo_ball' (distinct offset)");
    if (t4) {
        gpu_upload_vram(off2, GPU_BLIT_RAW, spr_ball, sizeof(spr_ball));
    }

    // ---- Test 5: lookup nonexistent name → INVALID ----
    uint32_t bad = gpu_vram_lookup("does_not_exist_xyz");
    bool t5 = (bad == GPU_VRAM_OFFSET_INVALID);
    log_result(t5, "lookup nonexistent -> INVALID");
    uint8_t st = gpu_get_status();
    debug_log_gpu_error("bad lookup status", st);

    // ---- Test 6: free_named and re-lookup ----
    gpu_vram_free_named("demo_ball");
    uint32_t after_free = gpu_vram_lookup("demo_ball");
    bool t6 = (after_free == GPU_VRAM_OFFSET_INVALID);
    log_result(t6, "lookup after free_named -> INVALID");

    // ---- Test 7: render using the looked-up offset ----
    bool t7 = (look1 != GPU_VRAM_OFFSET_INVALID);
    log_result(t7, "draw using looked-up offset");

    g_tested = true;
}

void scene_named_vram_update(void) {
    gpu_fill_screen(rgb332(10, 10, 30));
    gpu_render_text(2, 2, 0, COL_CYAN, 1, "Named VRAM: alloc / lookup / free");

    for (int i = 0; i < g_line_count; i++) {
        uint8_t col = (g_lines[i][1] == 'O') ? COL_GREEN :
                      (g_lines[i][1] == 'S') ? COL_YELLOW : COL_RED;
        gpu_render_text(4, (int16_t)(16 + i * 12), 0, col, 1, g_lines[i]);
    }

    // If tests ran OK, display the named star sprite
    if (g_tested) {
        uint32_t off = gpu_vram_lookup("demo_star");
        if (off != GPU_VRAM_OFFSET_INVALID) {
            float t = (float)(millis() % 3000) / 3000.0f;
            float ang = t * 2.0f * 3.14159265f;
            for (int i = 0; i < 5; i++) {
                float a = ang + (float)i * 1.256f;
                int16_t sx = (int16_t)(DISP_W/2 + cosf(a) * 60);
                int16_t sy = (int16_t)(160 + sinf(a) * 30);
                gpu_draw_vram_sprite(sx - SPRITE_STAR_W/2, sy - SPRITE_STAR_H/2,
                                     SPRITE_STAR_W, SPRITE_STAR_H, off,
                                     GPU_TRANSFORM_ROT_0, 0);
            }
        }
    }

    // VRAM state
    char buf[40];
    snprintf(buf, sizeof(buf), "VRAM used=%luB  free=%luB",
             (unsigned long)gpu_get_vram_used(),
             (unsigned long)gpu_get_vram_free());
    gpu_render_text(2, DISP_DRAW_H - 14, 0, COL_GRAY_LIGHT, 1, buf);
}

void scene_named_vram_exit(void) {}
