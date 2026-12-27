#ifndef PLATFORM_H
#define PLATFORM_H
/* What the program needs from the board: platform_esp32.cpp, or test/platform_pc.c */

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Same names and meaning as in the Pico SDK */
#define PICO_ERROR_TIMEOUT (-1)
uint32_t time_us_32(void);
int getchar_timeout_us(uint32_t timeout_us); /* from the USB serial port */
void sleep_ms(uint32_t ms);

uint32_t time_ms(void);                      /* also for interrupts and other tasks */

void platform_led(bool on);
bool platform_button_down(void);             /* the BOOT button, not debounced. The platform
                                              * calls button_sample() every millisecond. */

/* Call work(0) and work(1), at the same time if there are two cores, and wait */
void platform_both(void (*work)(int part));

/* Small numbers that survive switching off */
int platform_load(const char *key, int otherwise);
void platform_save(const char *key, int value);

uint32_t platform_free_heap(void);

/*---------------------------------------------------------------------------
 * The GPU
 *--------------------------------------------------------------------------*/
/* Current LVGL screen size, matching the active display profile */
int platform_screen_w(void);
int platform_screen_h(void);

/* The LVGL display. false: there is no PicoGPU, or its firmware is too old */
bool platform_display(void);

/* Switch the active display profile at runtime. false: GPU rejected it */
bool platform_set_profile(uint8_t profile_id);

/* Refresh indexed palette (e.g. 2bpp dark/light) without reconfiguring the profile */
void platform_update_palette(bool dark);

/* Pictures shown by the display, 60 per second, and when the last one was finished */
uint32_t platform_video_frames(void);
uint32_t platform_video_time_us(void);

typedef struct {
    uint32_t refreshes;      /* of LVGL */
    uint32_t tasks, slow_tasks;
    uint32_t lost_transfers; /* damaged on the wires; everything was drawn again */
    uint32_t restarts;       /* the GPU was reset */
    float spi_mhz;
} platform_gpu_stats_t;
void platform_gpu_stats(platform_gpu_stats_t *stats);

/* Spread the rounding of colors, see lv_picogpu_set_dither() */
void platform_set_dither(bool on);

/* Between these two LVGL does not draw, and gpu_* functions may be called, with the
 * lock held. They are collected and sent by gpu_batch_flush(), gpu_end_frame() and
 * queries. */
void platform_gpu_take(void);
void platform_gpu_give_back(void);
void platform_gpu_lock(void);
void platform_gpu_unlock(void);

/* gpu_system_config(), and the sound goes on, except next to a script heap. It uses the
 * last SOUND_BUFFER bytes of VRAM. */
void platform_gpu_profile(uint8_t profile, bool reserve_vm);

/* Pull the RESET pin. The GPU has no profile afterwards. */
bool platform_gpu_reset(void);

/*---------------------------------------------------------------------------
 * Sound
 *--------------------------------------------------------------------------*/
/* Memory on the GPU for samples that wait to be played: 85 ms. They also wait for
 * the drawing that was sent before them, which can take 40 ms. */
#define SOUND_BUFFER 8192

/* Sound over HDMI, 48 kHz mono. `fill` is called every few milliseconds; it asks
 * how many samples there is room for and writes them. */
void platform_audio_start(void (*fill)(void));
int platform_audio_wanted(void);
void platform_audio_write(const int16_t *samples, int count);

/* main.c */
void demo_setup(void);
void demo_loop(void);

#ifdef __cplusplus
}
#endif

#endif /* PLATFORM_H */
