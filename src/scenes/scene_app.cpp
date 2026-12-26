// scene_app.cpp — runs the demos of the GPU lab as apps. LVGL gives the GPU away while
// one is open. Click, left and right go from one to the next.

#include "scenes.h"
#include "apps/apps.h"
#include "audio.h"

#include <stdio.h>

const Scene scenes[] = {
    {  4000, scene_boot_init,         scene_boot_update,         scene_boot_exit },
    { 27000, scene_profiles_init,     scene_profiles_update,     scene_profiles_exit },  // 6 x 4.5 s
    {  6000, scene_dither_init,       scene_dither_update,       scene_dither_exit },
    {  6000, scene_blend_init,        scene_blend_update,        scene_blend_exit },
    {  8000, scene_primitives_init,   scene_primitives_update,   scene_primitives_exit },
    {  6000, scene_fpu_init,          scene_fpu_update,          scene_fpu_exit },
    {  6000, scene_sprites_init,      scene_sprites_update,      scene_sprites_exit },
    {  6000, scene_9patch_init,       scene_9patch_update,       scene_9patch_exit },
    {  6000, scene_text_init,         scene_text_update,         scene_text_exit },
    {  6000, scene_scissor_init,      scene_scissor_update,      scene_scissor_exit },
    {  6000, scene_chromakey_init,    scene_chromakey_update,    scene_chromakey_exit },
    {  8000, scene_regions_init,      scene_regions_update,      scene_regions_exit },
    {  6000, scene_tilemap_init,      scene_tilemap_update,      scene_tilemap_exit },
    {  4000, scene_named_vram_init,   scene_named_vram_update,   scene_named_vram_exit },
    {  6000, scene_display_list_init, scene_display_list_update, scene_display_list_exit },
    {  6000, scene_errors_init,       scene_errors_update,       scene_errors_exit },
    {  6000, scene_te_sync_init,      scene_te_sync_update,      scene_te_sync_exit },
    {  8000, scene_script_init,       scene_script_update,       scene_script_exit, true },
};
#define COUNT ((int)(sizeof scenes / sizeof scenes[0]))

uint32_t g_boot_caps;

static int  s_scene = -1;       // -1: LVGL has the GPU
static bool s_auto;             // slideshow
static uint32_t s_since, s_last_check;

bool lab_auto(void) { return s_auto; }
void lab_set_auto(bool on) {
    if (on == s_auto) return;
    s_auto  = on;
    s_since = time_ms();
    app_changed();
}

static bool s_standard;  // the GPU has the profile that most scenes use

void scene_profile(uint8_t profile, bool reserve_vm) {
    s_standard = false;
    platform_gpu_profile(profile, reserve_vm);
}

static void enter(int n) {
    s_scene = n;
    debug_log("--- Demo %d/%d: %s ---", n + 1, COUNT, lab_apps[n].name);
    // Uploads never give their memory back, only a new profile does. That makes the
    // monitor lose the picture for a moment, so not every time.
    if (!s_standard || gpu_get_vram_free() < 64 * 1024) {
        scene_profile(GPU_PROFILE_320x240_DOUBLE, false);
        s_standard = true;
        gpu_enable_frame_stats(true);
        debug_overlay_set_display(DISP_W, DISP_H, false);
    }
    gpu_set_pixel_format(GPU_PIXEL_FORMAT_RGB332);
    gpu_set_dither_mode(0x02);
    gpu_set_blend_mode(0x00);
    gpu_enable_transparency(false);
    scenes[n].init();
    gpu_batch_flush();
    s_since = s_last_check = time_ms();
}

void scene_open(const app_t *app) {
    if (s_scene < 0) { platform_gpu_take(); s_standard = false; }
    platform_gpu_lock();
    if (g_boot_caps == 0) g_boot_caps = gpu_get_capabilities();
    if (s_scene >= 0) scenes[s_scene].exit();
    enter(app->arg);
    platform_gpu_unlock();
}

void scene_close(void) {
    if (s_scene < 0) return;
    platform_gpu_lock();
    scenes[s_scene].exit();
    s_scene = -1;
    s_auto  = false;
    platform_gpu_unlock();
    platform_gpu_give_back();
}

static void go(int step) { app_open(&lab_apps[(s_scene + step + COUNT) % COUNT]); }

bool scene_key(app_key_t key) {
    switch (key) {
        case KEY_CLICK: case KEY_RIGHT: case KEY_OK: go(1); return true;
        case KEY_LEFT: go(-1); return true;
        case KEY_UP: case KEY_DOWN: lab_set_auto(!s_auto); return true;
        default: return false;
    }
}

void scene_tick(void) {
    const Scene &s = scenes[s_scene];
    const uint32_t shown = time_ms() - s_since;

    platform_gpu_lock();
    if (time_ms() - s_last_check > 1000) {
        s_last_check = time_ms();
        if (gpu_get_profile() == 0xFF) {  // the GPU has lost its power or was reset
            debug_log("The GPU has been reset");
            s_standard = false;
            if (gpu_wait_ready(100)) enter(s_scene);
            platform_gpu_unlock();
            return;
        }
    }
    if (s.draws_itself) {
        s.update();
        gpu_batch_flush();
    } else {
        char text[48] = "";
        if (shown < 3000) snprintf(text, sizeof text, "%d/%d %s   Hold: back", s_scene + 1, COUNT, lab_apps[s_scene].name);
        gpu_begin_frame();
        debug_overlay_begin_frame((uint8_t)s_scene);
        s.update();
        debug_overlay_draw(text[0] ? text : nullptr);
        gpu_end_frame();
        gpu_batch_flush();
    }
    platform_gpu_unlock();

    if (s_auto && shown >= s.duration_ms) go(1);
}
