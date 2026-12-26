// scene_display_list.cpp — Scene 14: Display Lists.
// Tests: BEGIN_DISPLAY_LIST, END_DISPLAY_LIST, EXEC_DISPLAY_LIST,
//        nested EXEC (depth 3), recording rejection of BLIT_SPRITE,
//        BEGIN while active (ERR_DISPLAY_LIST_ACTIVE).

#include "scenes.h"
#include <stdio.h>

// We use 3 VRAM display list slots.
// Slot 0: HUD bar (recorded once)
// Slot 1: inner panel (recorded once, called from slot 0)
// Slot 2: icon row (recorded once, called from slot 1 — depth 3)

static uint32_t g_dl0_vram = 0;
static uint32_t g_dl1_vram = 0;
static uint32_t g_dl2_vram = 0;
static bool     g_recorded = false;
static char     g_status_lines[6][48];
static int      g_status_count = 0;

static void status(bool ok, const char *msg) {
    if (g_status_count < 6) {
        snprintf(g_status_lines[g_status_count], 48,
                 "[%s] %s", ok ? "OK" : "FAIL", msg);
        g_status_count++;
    }
    debug_log("[DL] %s: %s", ok ? "PASS" : "FAIL", msg);
}

// Reserve VRAM by uploading zeroes (the upload moves the bump pointer).
static uint32_t reserve_vram(uint32_t bytes) {
    static const uint8_t z[128] = {};
    const uint32_t base = gpu_get_vram_used();
    for (uint32_t done = 0; done < bytes; done += sizeof(z)) {
        const uint32_t n = bytes - done < sizeof(z) ? bytes - done : sizeof(z);
        gpu_upload_vram(base + done, GPU_BLIT_RAW, z, n);
    }
    return base;
}

void scene_display_list_init(void) {
    debug_log("=== SCENE 14: DISPLAY LISTS ===");
    g_recorded    = false;
    g_status_count = 0;

    if (!(g_boot_caps & GPU_CAP_DISPLAY_LIST)) {
        snprintf(g_status_lines[g_status_count++], 48, "[SKIP] DL not in caps");
        debug_log("Display lists not in capabilities");
        return;
    }

    // Allocate VRAM for each display list. A list needs its body plus an 8-byte
    // header and a 2-byte checksum. The error tests below record into their own
    // scratch area so they cannot overwrite a list that is replayed later.
    g_dl2_vram = reserve_vram(512 + 16);
    g_dl1_vram = reserve_vram(1024 + 16);
    g_dl0_vram = reserve_vram(2048 + 16);
    const uint32_t scratch = reserve_vram(128);

    // ---- Record DL slot 2 (icon row — innermost) ----
    gpu_begin_display_list(2, g_dl2_vram, 512);
    for (int i = 0; i < 8; i++) {
        uint8_t c = rgb332((uint8_t)(i*30), 200, (uint8_t)(255-i*25));
        gpu_circle_filled((int16_t)(14 + i * 18), 138, 6, c);
    }
    gpu_render_text(6, 147, 0, COL_GRAY_LIGHT, 1, "DL2: icon row");
    gpu_end_display_list();
    status(gpu_get_status() == GPU_ERR_OK, "Record DL slot 2");

    // ---- Record DL slot 1 (inner panel, calls DL2) ----
    gpu_begin_display_list(1, g_dl1_vram, 1024);
    gpu_rect(2, 90, DISP_W - 4, 78, 2, COL_TEAL);
    gpu_render_text(6, 95, 0, COL_WHITE, 1, "DL1: panel (calls DL2 below)");
    gpu_exec_display_list(2);   // nested depth 2
    gpu_render_text(6, 157, 0, COL_GRAY_LIGHT, 1, "DL1: end");
    gpu_end_display_list();
    status(gpu_get_status() == GPU_ERR_OK, "Record DL slot 1 (nests DL2)");

    // ---- Record DL slot 0 (HUD, calls DL1 which calls DL2 — depth 3) ----
    gpu_begin_display_list(0, g_dl0_vram, 2048);
    gpu_rect_filled(0, 78, DISP_W, 92, rgb332(10, 20, 40));
    gpu_render_text(4, 80, 0, COL_CYAN, 1, "DL0: HUD (calls DL1)");
    gpu_exec_display_list(1);   // depth 1 → 2 → 3
    gpu_render_text(4, 170, 0, COL_CYAN, 1, "DL0: end");
    gpu_end_display_list();
    status(gpu_get_status() == GPU_ERR_OK, "Record DL slot 0 (3-deep nest)");

    // ---- Test: BEGIN while already active → ERR_DISPLAY_LIST_ACTIVE ----
    gpu_begin_display_list(3, scratch, 64);
    gpu_begin_display_list(3, scratch, 64);  // should fail
    uint8_t st = gpu_get_status();
    status(st == GPU_ERR_DISPLAY_LIST_ACTIVE, "Double-BEGIN -> ERR_DL_ACTIVE");
    gpu_end_display_list(); // close the active one

    // ---- Test: BLIT_SPRITE during recording → ERR_FEATURE_UNAVAILABLE ----
    gpu_begin_display_list(3, scratch, 64);
    static const uint8_t dummy[4] = {0,0,0,0};
    gpu_blit_sprite(0, 0, 2, 2, GPU_BLIT_RAW, dummy, 4);
    st = gpu_get_status();
    status(st == GPU_ERR_FEATURE_UNAVAILABLE, "BLIT in DL -> ERR_FT_UNAVAIL");
    gpu_end_display_list();

    g_recorded = true;
    debug_log("Display list recording complete.");
}

void scene_display_list_update(void) {
    gpu_fill_screen(rgb332(8, 8, 22));

    gpu_render_text(2, 2, 0, COL_CYAN, 1, "Display Lists: Record + Nested Exec");

    // Static recorded elements
    gpu_render_text(2, 14, 0, COL_WHITE, 1, "Static scene (direct):");
    gpu_rect_rounded_filled(2, 24, DISP_W - 4, 50, 6, rgb332(20, 40, 60));
    gpu_render_text(8, 30, 0, COL_YELLOW, 1, "Direct primitives above DL replay");
    gpu_render_text(8, 42, 0, COL_WHITE, 1,  "below -> replay 3-deep nested DL:");

    // Replay DL0 (which nests DL1 nests DL2)
    if (g_recorded) {
        gpu_exec_display_list(0);
    }

    // Animated element on top (direct, not recorded)
    float t = (float)(millis() % 2000) / 2000.0f;
    int16_t ax = (int16_t)(20 + t * (DISP_W - 40));
    gpu_circle_filled(ax, 184, 5, COL_RED);  // direct, over the replayed list

    // Status
    for (int i = 0; i < g_status_count; i++) {
        uint8_t col = (g_status_lines[i][1] == 'O') ? COL_GREEN :
                      (g_status_lines[i][1] == 'S') ? COL_YELLOW : COL_RED;
        // Print in small font at very bottom
        if (i < 3) gpu_render_text(2, (int16_t)(DISP_DRAW_H - 38 + i * 12),
                                   0, col, 1, g_status_lines[i]);
    }
}

void scene_display_list_exit(void) {}
