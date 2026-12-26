#ifndef SETTINGS_H
#define SETTINGS_H
/* What the user chose. Every change takes effect at once and is remembered. */

#include <stdbool.h>

typedef enum { MUSIC_TETRIS, MUSIC_RAIN, MUSIC_NOISE, MUSIC_OFF, MUSIC_COUNT } music_t;

typedef struct {
    bool dark;
    bool dither;
    int music;   /* music_t */
    int volume;  /* 0 to 100 */
} settings_t;

extern settings_t settings;
extern const char *const music_names[MUSIC_COUNT];

void settings_load(void);   /* before the user interface exists */
void settings_set_dark(bool on);
void settings_set_dither(bool on);
void settings_set_music(int music);
void settings_set_volume(int volume);

#endif /* SETTINGS_H */
