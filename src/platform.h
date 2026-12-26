#ifndef PLATFORM_H
#define PLATFORM_H
/* What the demo needs from the board. The original called the Pico SDK for this. */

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

void platform_led(bool on);
bool platform_button_down(void);             /* the BOOT button, not debounced. The platform
                                              * calls lv_port_indev_sample() every millisecond. */

/* Call work(0) and work(1), at the same time if there are two cores, and wait */
void platform_both(void (*work)(int part));

/* Pictures shown by the display, 60 per second */
uint32_t platform_video_frames(void);

/* How often the HDMI signal had to be started again because the GPU was reset */
uint32_t platform_video_restarts(void);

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
