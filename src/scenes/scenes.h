#pragma once
// scenes.h — the demos of PicoGPU_Demo, and what they need from the program around them.
//
// They are the same as there, apart from the three that start the GPU anew (boot,
// profiles, display sync) and use platform.h for it. scene_app.cpp runs them.

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "color_utils.h"
#include "gpu_driver.h"
#include "platform.h"

struct Scene {
    uint32_t duration_ms;   // in the slideshow
    void (*init)(void);
    void (*update)(void);
    void (*exit)(void);
    bool draws_itself;      // no frame around update(): the GPU produces the picture
};
extern const Scene scenes[];

// The profile that most of them use
#define DISP_W 320
#define DISP_H 240
#define DISP_STATUS_BAR_H 12
#define DISP_DRAW_H (DISP_H - DISP_STATUS_BAR_H)

// Start the GPU with another one. The next demo gets the usual profile back.
void scene_profile(uint8_t profile, bool reserve_vm);

extern uint32_t g_boot_caps;  // gpu_get_capabilities(), asked once

static inline uint32_t millis(void) { return time_ms(); }
static inline uint32_t micros(void) { return time_us_32(); }
static inline void delay(uint32_t ms) { gpu_batch_flush(); sleep_ms(ms); }  // for the GPU to do something

// overlay.cpp: the status bar and the log
void debug_overlay_set_display(int16_t w, int16_t h, bool rgb565_mode, bool still_picture = false);
void debug_overlay_begin_frame(uint8_t scene_idx);
void debug_overlay_draw(const char *instead);  // text in place of the numbers, or NULL
void debug_log(const char *fmt, ...);
void debug_log_gpu_error(const char *context, uint8_t err);

#define SCENE(name) void scene_##name##_init(void); void scene_##name##_update(void); void scene_##name##_exit(void)
SCENE(boot); SCENE(profiles); SCENE(dither); SCENE(blend); SCENE(primitives); SCENE(fpu);
SCENE(sprites); SCENE(9patch); SCENE(text); SCENE(scissor); SCENE(chromakey); SCENE(regions);
SCENE(tilemap); SCENE(named_vram); SCENE(display_list); SCENE(errors); SCENE(te_sync); SCENE(script);
#undef SCENE
