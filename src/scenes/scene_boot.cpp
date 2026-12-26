// scene_boot.cpp — Scene 0: Hardware reset, capability discovery, init splash.
// Tests: RESET pin, SOFT_RESET, GET_VERSION, GET_CAPABILITIES, GET_PROFILE,
//        GET_VM_STATE, SYSTEM_CONFIG, ENABLE_FRAME_STATS.

#include "scenes.h"
#include <stdio.h>

static uint8_t  g_ver_major = 0, g_ver_minor = 0;
static uint16_t g_ver_patch = 0;
static uint8_t  g_profile = 0;

// Forward declare helper
static void draw_splash(void);

// =============================================================================
// scene_boot_init — called once on entry
// =============================================================================
void scene_boot_init(void) {
    debug_log("=== SCENE 0: BOOT SEQUENCE ===");

    // --- Step 1: Hardware RESET ---
    debug_log("Pulsing RESET pin...");
    bool ok = platform_gpu_reset();
    debug_log("RESET complete, GPU ready: %s", ok ? "YES" : "NO ANSWER");

    // --- Step 2: Query version (GPU is UNINITIALIZED — queries always work) ---
    gpu_get_version(&g_ver_major, &g_ver_minor, &g_ver_patch);
    debug_log("Firmware version: %u.%u.%u", g_ver_major, g_ver_minor, g_ver_patch);

    // --- Step 3: Get profile (should be 0xFF = UNINITIALIZED) ---
    g_profile = gpu_get_profile();
    debug_log("Profile before init: 0x%02X (expect 0xFF)", g_profile);

    // --- Step 4: Get capabilities (cached globally — all scenes use g_boot_caps) ---
    g_boot_caps = gpu_get_capabilities();
    debug_log("Capabilities: 0x%08lX", (unsigned long)g_boot_caps);
    debug_log("  RP2350:          %s", (g_boot_caps & GPU_CAP_RP2350)         ? "YES" : "no");
    debug_log("  RGB565:          %s", (g_boot_caps & GPU_CAP_RGB565)         ? "YES" : "no");
    debug_log("  FPU_PRIMITIVES:  %s", (g_boot_caps & GPU_CAP_FPU_PRIMITIVES) ? "YES" : "no");
    debug_log("  DISPLAY_LIST:    %s", (g_boot_caps & GPU_CAP_DISPLAY_LIST)   ? "YES" : "no");
    debug_log("  NAMED_VRAM:      %s", (g_boot_caps & GPU_CAP_NAMED_VRAM)     ? "YES" : "no");
    debug_log("  DITHERING:       %s", (g_boot_caps & GPU_CAP_DITHERING)      ? "YES" : "no");
    debug_log("  EVENT_BUFFER:    %s", (g_boot_caps & GPU_CAP_EVENT_BUFFER)   ? "YES" : "no");
    debug_log("  FRAME_STATS:     %s", (g_boot_caps & GPU_CAP_FRAME_STATS)    ? "YES" : "no");
    debug_log("  PAWN_VM:         %s", (g_boot_caps & GPU_CAP_PAWN_VM)        ? "YES" : "no");

    // --- Step 5: VM state (nothing reserved yet) ---
    {
        uint8_t vm_resp[2] = {0xFF, 0xFF};
        gpu_query(GPU_OP_GET_VM_STATE, nullptr, 0, vm_resp, 2);
        debug_log("VM state: status=%u heap_pct=%u (expect 0,0 before SYSTEM_CONFIG)", vm_resp[0], vm_resp[1]);
    }

    // --- Step 6: SOFT_RESET then re-init (tests SOFT_RESET) ---
    debug_log("Issuing SOFT_RESET...");
    gpu_soft_reset();
    delay(50);  // give GPU time to settle
    gpu_wait_not_busy(1000);
    debug_log("SOFT_RESET done, profile now: 0x%02X", gpu_get_profile());

    // --- Step 7: Initialize with main profile ---
    debug_log("Initializing GPU profile 0x01 (320x240 double)...");
    scene_profile(GPU_PROFILE_320x240_DOUBLE, false);

    g_profile = gpu_get_profile();
    debug_log("Active profile: 0x%02X (expect 0x01)", g_profile);

    // --- Step 8: Set global state ---
    gpu_set_pixel_format(GPU_PIXEL_FORMAT_RGB332);
    gpu_set_dither_mode(0x02);   // 4×4 Bayer — best quality
    gpu_enable_frame_stats(true);

    // Verify status is OK
    uint8_t st = gpu_get_status();
    debug_log_gpu_error("After init setup", st);

    debug_log("Boot scene init complete.");
}

// =============================================================================
// scene_boot_update — called every frame
// =============================================================================
void scene_boot_update(void) {
    // Static content, but the profile is double-buffered and loop() flips every
    // frame, so both buffers need it.
    draw_splash();
}

// =============================================================================
// scene_boot_exit
// =============================================================================
void scene_boot_exit(void) {
    debug_log("=== SCENE 0 EXIT ===");
}

// =============================================================================
// draw_splash — one-shot splash screen
// =============================================================================
static void draw_splash(void) {
    gpu_fill_screen(COL_NAVY);

    // Title
    gpu_render_text(10, 20, 0, COL_CYAN,  2, "PicoGPU DEMO");
    gpu_render_text(10, 50, 0, COL_WHITE, 1, "Feature Coverage Demo");

    // Separator line
    gpu_line(10, 65, DISP_W - 10, 65, 1, COL_GRAY_MID);

    // Version
    char buf[64];
    snprintf(buf, sizeof(buf), "Firmware v%u.%u.%u",
             g_ver_major, g_ver_minor, g_ver_patch);
    gpu_render_text(10, 75, 0, COL_YELLOW, 1, buf);

    // Profile
    snprintf(buf, sizeof(buf), "Profile: 0x%02X  320x240 DBL  8bpp", g_profile);
    gpu_render_text(10, 90, 0, COL_GRAY_LIGHT, 1, buf);

    // SPI link test result
    platform_gpu_stats_t link;  // measured when the program started
    platform_gpu_stats(&link);
    const bool link_ok = link.spi_mhz >= 20;
    snprintf(buf, sizeof(buf), "SPI: %.1f MHz", link.spi_mhz);
    gpu_render_text(10, 100, 0, link_ok ? COL_GREEN : COL_RED, 1, buf);

    // Capabilities table
    gpu_render_text(10, 110, 0, COL_WHITE, 1, "Capabilities:");
    int16_t cy = 122;
    const struct { uint32_t bit; const char *name; } cap_table[] = {
        { GPU_CAP_RP2350,        "RP2350"        },
        { GPU_CAP_RGB565,        "RGB565"        },
        { GPU_CAP_FPU_PRIMITIVES,"FPU Prims"     },
        { GPU_CAP_DISPLAY_LIST,  "Display Lists" },
        { GPU_CAP_NAMED_VRAM,    "Named VRAM"    },
        { GPU_CAP_DITHERING,     "Dithering"     },
        { GPU_CAP_EVENT_BUFFER,  "Events"        },
        { GPU_CAP_FRAME_STATS,   "Frame Stats"   },
        { GPU_CAP_PAWN_VM,       "Pawn VM"       },
    };
    for (int i = 0; i < 9; i++) {
        bool present = (g_boot_caps & cap_table[i].bit) != 0;
        uint8_t col = present ? COL_GREEN : COL_RED;
        snprintf(buf, sizeof(buf), "[%s] %s", present ? "OK" : "--", cap_table[i].name);
        gpu_render_text(20, cy, 0, col, 1, buf);
        cy += 10;
        if (cy > DISP_DRAW_H - 10) break;
    }

    // Border decoration
    gpu_rect(2, 2, DISP_W - 4, DISP_DRAW_H - 4, 2, COL_CYAN);
    gpu_rect(5, 5, DISP_W - 10, DISP_DRAW_H - 10, 1, COL_NAVY);

    // Corner stars (decorative)
    gpu_circle_filled(10, 10, 4, COL_YELLOW);
    gpu_circle_filled(DISP_W - 10, 10, 4, COL_YELLOW);
    gpu_circle_filled(10, DISP_DRAW_H - 10, 4, COL_YELLOW);
    gpu_circle_filled(DISP_W - 10, DISP_DRAW_H - 10, 4, COL_YELLOW);
}
