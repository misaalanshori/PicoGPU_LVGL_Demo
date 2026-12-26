// scene_errors.cpp — Scene 15: Error Injection + Recovery Testing.
// Deliberately sends bad commands and verifies GET_STATUS returns the correct error code.
// Tests most error code constants from gpu_opcodes.h.

#include "scenes.h"
#include <stdio.h>

struct ErrorTest {
    const char *name;
    uint8_t     expected_err;
    bool        passed;
    bool        ran;
};

static ErrorTest g_tests[12];
static int       g_test_count = 0;
static bool      g_all_ran    = false;

static void add_test(const char *name, uint8_t expected, uint8_t actual) {
    if (g_test_count >= 12) return;
    ErrorTest &t = g_tests[g_test_count++];
    t.name         = name;
    t.expected_err = expected;
    t.passed       = (actual == expected);
    t.ran          = true;
    debug_log("[ErrTest] %s: expected=0x%02X got=0x%02X %s",
              name, expected, actual, t.passed ? "PASS" : "FAIL");
}

void scene_errors_init(void) {
    debug_log("=== SCENE 15: ERROR INJECTION ===");
    g_test_count = 0;
    g_all_ran    = false;

    // ---- ERR_UNKNOWN_OPCODE: send opcode 0xFE (undefined) ----
    gpu_send_command(0xFE, nullptr, 0);
    add_test("Unknown opcode 0xFE", GPU_ERR_UNKNOWN_OPCODE, gpu_get_status());

    // ---- ERR_INVALID_PARAM: SYSTEM_CONFIG with bad profile 0xAA ----
    // We skip the wait_not_busy here since we want the error, not the profile
    {   uint8_t p[2] = { 0xAA, 0x00 };
        gpu_send_command(GPU_OP_SYSTEM_CONFIG, p, 2);
        uint8_t st = gpu_get_status();
        add_test("Bad profile 0xAA", GPU_ERR_INVALID_PARAM, st);
        // GPU remains in ACTIVE — no need to re-init
    }

    // ---- ERR_INVALID_PARAM: SET_PIXEL_FORMAT with wrong bpp class ----
    // Active profile is 8bpp; sending 0x10 (RGB565, 16bpp class) is invalid
    gpu_set_pixel_format(0x10);
    add_test("Wrong pixel format class", GPU_ERR_INVALID_PARAM, gpu_get_status());

    // ---- ERR_CLIP_STACK_UNDERFLOW: pop empty stack ----
    // Ensure stack is empty first
    for (int i = 0; i < 8; i++) gpu_pop_clip_rect();
    gpu_pop_clip_rect();
    add_test("Pop empty scissor stack", GPU_ERR_CLIP_STACK_UNDERFLOW, gpu_get_status());

    // ---- ERR_CLIP_STACK_OVERFLOW: push 9 times ----
    for (int i = 0; i < 9; i++) gpu_push_clip_rect(0, 0, DISP_W, DISP_H);
    add_test("9th push -> overflow", GPU_ERR_CLIP_STACK_OVERFLOW, gpu_get_status());
    for (int i = 0; i < 8; i++) gpu_pop_clip_rect(); // clean up

    // ---- ERR_VRAM_NOT_FOUND: lookup nonexistent name ----
    gpu_vram_lookup("__nonexistent_name_xyz__");
    add_test("Lookup nonexistent name", GPU_ERR_VRAM_NOT_FOUND, gpu_get_status());

    // ---- ERR_NO_DISPLAY_LIST: END_DISPLAY_LIST without BEGIN ----
    gpu_end_display_list();
    add_test("END_DL without BEGIN", GPU_ERR_NO_DISPLAY_LIST, gpu_get_status());

    // ---- ERR_DISPLAY_LIST_ACTIVE: double BEGIN ----
    {   uint32_t off = gpu_get_vram_used();
        gpu_begin_display_list(0, off, 128);
        gpu_begin_display_list(1, off+128, 128);
        add_test("Double BEGIN_DL", GPU_ERR_DISPLAY_LIST_ACTIVE, gpu_get_status());
        gpu_end_display_list(); // close the active recording
    }

    // ---- ERR_VM_UNAVAILABLE: SET_VM_MODE ----
    {   uint8_t mode = 0x00;
        gpu_send_command(GPU_OP_SET_VM_MODE, &mode, 1);
        uint8_t st = gpu_get_status();
        bool vm_expected = (st == GPU_ERR_VM_UNAVAILABLE || st == GPU_ERR_FEATURE_UNAVAILABLE);
        if (g_test_count < 12) {
            g_tests[g_test_count].name         = "SET_VM_MODE (expect UNAVAIL)";
            g_tests[g_test_count].expected_err = GPU_ERR_VM_UNAVAILABLE;
            g_tests[g_test_count].passed       = vm_expected;
            g_tests[g_test_count].ran          = true;
            g_test_count++;
            debug_log("[ErrTest] SET_VM_MODE: got=0x%02X %s", st, vm_expected?"PASS":"FAIL");
        }
    }

    // ---- ERR_OK: valid command after all errors (recovery check) ----
    gpu_rect_filled(0, 0, 1, 1, COL_BLACK); // should always succeed
    add_test("Recovery: rect after errors", GPU_ERR_OK, gpu_get_status());

    g_all_ran = true;
    int passed = 0;
    for (int i = 0; i < g_test_count; i++) if (g_tests[i].passed) passed++;
    debug_log("Error tests: %d/%d passed", passed, g_test_count);
}

void scene_errors_update(void) {
    gpu_fill_screen(rgb332(20, 8, 8));
    gpu_render_text(2, 2, 0, COL_RED, 1, "Error Injection & Recovery Tests");
    gpu_line(0, 13, DISP_W, 13, 1, COL_GRAY_DARK);

    int passed = 0;
    for (int i = 0; i < g_test_count; i++) {
        if (g_tests[i].passed) passed++;
        uint8_t col = g_tests[i].passed ? COL_GREEN : COL_RED;
        char buf[48];
        snprintf(buf, sizeof(buf), "[%s] 0x%02X %s",
                 g_tests[i].passed ? "OK" : "XX",
                 g_tests[i].expected_err,
                 g_tests[i].name);
        gpu_render_text(2, (int16_t)(16 + i * 11), 0, col, 1, buf);
    }

    // Summary
    char sum[32];
    snprintf(sum, sizeof(sum), "Result: %d / %d passed", passed, g_test_count);
    uint8_t sum_col = (passed == g_test_count) ? COL_GREEN : COL_ORANGE;
    gpu_render_text(2, DISP_DRAW_H - 18, 0, sum_col, 1, sum);

    if (passed < g_test_count) {
        gpu_render_text(2, DISP_DRAW_H - 28, 0, COL_YELLOW, 1,
                        "Check serial for details!");
    }
}

void scene_errors_exit(void) {
    // Ensure the GPU is back in a clean state
    gpu_set_pixel_format(GPU_PIXEL_FORMAT_RGB332);
    gpu_set_blend_mode(0x00);
    gpu_set_dither_mode(0x02);
    // Clean scissor stack
    for (int i = 0; i < 8; i++) gpu_pop_clip_rect();
    debug_log("Error scene exit — GPU state restored.");
}
