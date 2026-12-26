#include "settings.h"
#include "app.h"
#include "platform.h"
#include "ui.h"

settings_t settings;
const char *const music_names[MUSIC_COUNT] = { "Tetris", "Rain", "Noise", "Off" };

static int limit(int v, int least, int most) { return v < least ? least : v > most ? most : v; }

void settings_load(void) {
    settings.dark   = platform_load("dark", 1) != 0;
    settings.dither = platform_load("dither", 0) != 0;
    settings.music  = limit(platform_load("music", MUSIC_TETRIS), 0, MUSIC_COUNT - 1);
    settings.volume = limit(platform_load("volume", 60), 0, 100);
}

void settings_set_dark(bool on) {
    if (on == settings.dark) return;
    settings.dark = on;
    platform_save("dark", on);
    ui_set_dark(on);
    app_changed();
}

void settings_set_dither(bool on) {
    if (on == settings.dither) return;
    settings.dither = on;
    platform_save("dither", on);
    platform_set_dither(on);
    app_changed();
}

void settings_set_music(int music) {
    settings.music = limit(music, 0, MUSIC_COUNT - 1);
    platform_save("music", settings.music);
    app_changed();
}

void settings_set_volume(int volume) {
    settings.volume = limit(volume, 0, 100);
    platform_save("volume", settings.volume);
    app_changed();
}
