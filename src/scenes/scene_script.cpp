// scene_script.cpp — Scene 17: a Pawn script draws everything on the GPU.
// Tests: RESERVE_VM, LOAD_PROCEDURE, SET_VM_MODE, SCHEDULE_PROCEDURE (VBLANK),
//        EXEC_PROCEDURE with arguments, script faults, VM_RESET.
//
// After loading, the host sends one small packet per second. The script is in
// src/scripts/show.p; show.h is its compiled form.

#include "scenes.h"
#include "asset_sprites.h"
#include "show.h"

static bool     g_running  = false;
static uint32_t g_next     = 0;
static int32_t  g_score    = 0;
static uint32_t g_updates  = 0;

// Results and errors of procedures arrive in the GPU's event queue.
static bool wait_result(int32_t *result) {
    for (int i = 0; i < 100; i++) {
        gpu_event_record_t ev[16];
        const uint8_t n = gpu_get_events(ev, 16);
        for (uint8_t k = 0; k < n; k++) {
            if (ev[k].event_type == GPU_EVT_VM_PROC_DONE && !(ev[k].flags & GPU_EVT_FLAG_SKIPPED)) {
                *result = (int32_t)ev[k].payload;
                return true;
            }
        }
        delay(1);
    }
    return false;
}

void scene_script_init(void) {
    debug_log("=== SCENE 17: PAWN SCRIPT ===");
    g_running = false;
    if (!(g_boot_caps & GPU_CAP_PAWN_VM)) {
        debug_log("[VM] SKIP: this firmware has no Pawn VM");
        return;
    }

    scene_profile(GPU_PROFILE_320x240_DOUBLE, true);
    gpu_set_pixel_format(GPU_PIXEL_FORMAT_RGB332);

    // The script finds the sprite by its name.
    const uint32_t at = gpu_vram_alloc_named("star", sizeof(spr_star));
    if (at != GPU_VRAM_OFFSET_INVALID) gpu_upload_vram(at, GPU_BLIT_RAW, spr_star, sizeof(spr_star));

    const uint32_t t0 = millis();
    if (!gpu_load_procedure(0, show_amx, sizeof(show_amx))) {
        debug_log("[VM] FAIL: script not accepted, status 0x%02X", gpu_get_status());
        return;
    }
    uint8_t state = 0, heap = 0;
    gpu_get_vm_state(&state, &heap);
    debug_log("[VM] PASS: %u bytes loaded in %lu ms, %u%% of the VM heap used",
              (unsigned)sizeof(show_amx), (unsigned long)(millis() - t0), heap);

    // The second core runs the script; the SPI link stays free.
    gpu_set_vm_mode(GPU_VM_MODE_PARALLEL);
    int32_t result = -1;
    gpu_exec_procedure("setup", nullptr, 0);
    const bool ok = wait_result(&result) && result == 0;
    debug_log("[VM] %s: setup() returned %ld", ok ? "PASS" : "FAIL", (long)result);
    if (!ok) return;

    gpu_schedule_procedure("on_vblank", GPU_TRIGGER_VBLANK);
    debug_log("[VM] %s: on_vblank() scheduled", gpu_get_status() == GPU_ERR_OK ? "PASS" : "FAIL");
    g_running = true;
    g_next    = millis();
    g_score   = 0;
    g_updates = 0;
}

void scene_script_update(void) {
    if (!g_running) {
        gpu_begin_frame();
        gpu_fill_screen(0);
        gpu_render_text(8, 110, 0, 0xFFFF, 1, "Scripts are not available, see serial log");
        gpu_end_frame();
        delay(100);
        return;
    }
    if ((int32_t)(millis() - g_next) < 0) {
        delay(5);
        return;
    }
    g_next += 1000;

    g_score += 137 + (int32_t)(millis() % 400);
    gpu_exec_procedure("on_state", &g_score, 1);

    // Once per scene, call a function that reads past the end of an array.
    if (++g_updates == 3) {
        const int32_t index = 99;
        gpu_exec_procedure("faulty", &index, 1);
        delay(20);
        gpu_event_record_t ev[16];
        const uint8_t n = gpu_get_events(ev, 16);
        bool caught = false;
        for (uint8_t i = 0; i < n; i++) {
            if (ev[i].event_type == GPU_EVT_ERROR && GPU_EVT_ERROR_CODE(ev[i].payload) == GPU_ERR_VM_FAULT) {
                caught = true;
                debug_log("[VM] PASS: faulty() was stopped, interpreter error %u at offset 0x%x",
                          GPU_EVT_ERROR_VM_CODE(ev[i].payload), GPU_EVT_ERROR_VM_OFFSET(ev[i].payload));
            }
        }
        if (!caught) debug_log("[VM] FAIL: faulty() was not reported");
    }
}

void scene_script_exit(void) {
    if (g_boot_caps & GPU_CAP_PAWN_VM) gpu_vm_reset();
}
