#ifndef SETTINGS_H
#define SETTINGS_H
/* What the user chose. Every change takes effect at once and is remembered. */

#include <stdbool.h>
#include <stdint.h>

typedef enum { MUSIC_TETRIS, MUSIC_RAIN, MUSIC_NOISE, MUSIC_OFF, MUSIC_COUNT } music_t;

#define PROFILE_CONFIRM_MS 15000u

typedef struct {
    bool dark;
    bool dither;
    int music;       /* music_t */
    int volume;      /* 0 to 100 */
    uint8_t profile; /* GPU_PROFILE_* */
} settings_t;

extern settings_t settings;
extern const char *const music_names[MUSIC_COUNT];

void settings_load(void);   /* before the user interface exists */
void settings_set_dark(bool on);
void settings_set_dither(bool on);
void settings_set_music(int music);
void settings_set_volume(int volume);

/* Switch profile immediately with a 15-second confirmation timeout; only persisted on confirm. */
bool settings_try_profile(uint8_t profile_id);
void settings_confirm_profile(void);
void settings_revert_profile(void);
bool settings_profile_confirming(void);
uint32_t settings_profile_confirm_ms(void);
uint8_t settings_previous_profile(void);
void settings_background(void); /* call from app_tick() to handle 15s auto-revert */

#endif /* SETTINGS_H */
