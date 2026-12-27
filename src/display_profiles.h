#ifndef DISPLAY_PROFILES_H
#define DISPLAY_PROFILES_H
/* All 32 PicoGPU display profiles, plus tuned palettes for 4bpp and 2bpp UI modes. */

#include "gpu_profiles.h"
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Highest-fidelity native ~16:9 profile with 256 colors, 60 Hz and HDMI sound. */
#define DISPLAY_DEFAULT_PROFILE GPU_PROFILE_848x480_SINGLE

typedef struct {
    uint8_t id;
    uint16_t w, h;
    uint16_t sig_w, sig_h;
    uint8_t hz;
    uint8_t bits;       /* 16, 8, 4, 2, 1 */
    uint8_t buffers;    /* GPU_BUFFERING_SINGLE / DOUBLE / DEFERRED */
    uint16_t vram_kb;
    bool has_sound;
    const char *label;  /* short, e.g. "848x480 8bpp" */
    const char *detail; /* e.g. "848x480@60, 256 col, 47 KB" */
} display_profile_t;

extern const display_profile_t display_profiles[];
extern const int display_profile_count;

const display_profile_t *display_profile_find(uint8_t id);
int display_profile_index(uint8_t id);

/* Palette for low-bpp modes (4bpp and 2bpp). Returns NULL for 16bpp, 8bpp and 1bpp. */
const uint16_t *display_palette_for(uint8_t bits, bool dark, uint8_t *pixel_format, uint16_t *count);

#ifdef __cplusplus
}
#endif

#endif /* DISPLAY_PROFILES_H */
