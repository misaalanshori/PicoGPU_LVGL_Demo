#include "settings.h"
#include "app.h"
#include "display_profiles.h"
#include "platform.h"
#include "ui.h"

settings_t settings;
const char *const music_names[MUSIC_COUNT] = { "Tetris", "Rain", "Noise", "Off" };

static uint8_t saved_profile = DISPLAY_DEFAULT_PROFILE;
static bool confirming;
static uint32_t confirm_until;

static int limit(int v, int least, int most) { return v < least ? least : v > most ? most : v; }

void settings_load(void) {
    settings.dark   = platform_load("dark", 1) != 0;
    settings.dither = platform_load("dither", 0) != 0;
    settings.music  = limit(platform_load("music", MUSIC_TETRIS), 0, MUSIC_COUNT - 1);
    settings.volume = limit(platform_load("volume", 60), 0, 100);
    const uint8_t p = (uint8_t)platform_load("profile", DISPLAY_DEFAULT_PROFILE);
    settings.profile = display_profile_find(p) ? p : DISPLAY_DEFAULT_PROFILE;
    saved_profile = settings.profile;
    confirming = false;
}

void settings_set_dark(bool on) {
    if (on == settings.dark) return;
    settings.dark = on;
    platform_save("dark", on);
    ui_set_dark(on);
    platform_update_palette(on);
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

bool settings_try_profile(uint8_t profile_id) {
    if (!display_profile_find(profile_id)) return false;
    if (profile_id == settings.profile && !confirming) return true;
    if (!confirming) saved_profile = settings.profile;
    if (!platform_set_profile(profile_id)) {
        ui_toast("Profile not supported");
        return false;
    }
    settings.profile = profile_id;
    confirming = (profile_id != saved_profile);
    confirm_until = time_ms() + PROFILE_CONFIRM_MS;
    ui_resolution_changed();
    app_reopen();
    app_changed();
    return true;
}

void settings_confirm_profile(void) {
    if (!confirming) return;
    confirming = false;
    saved_profile = settings.profile;
    platform_save("profile", settings.profile);
    app_reopen();
    ui_toast("Display settings saved");
    app_changed();
}

void settings_revert_profile(void) {
    if (!confirming) return;
    confirming = false;
    platform_set_profile(saved_profile);
    settings.profile = saved_profile;
    ui_resolution_changed();
    app_reopen();
    ui_toast("Display settings reverted");
    app_changed();
}

bool settings_profile_confirming(void) { return confirming; }

uint32_t settings_profile_confirm_ms(void) {
    if (!confirming) return 0;
    const int32_t left = (int32_t)(confirm_until - time_ms());
    return left > 0 ? (uint32_t)left : 0;
}

uint8_t settings_previous_profile(void) { return saved_profile; }

void settings_background(void) {
    if (confirming && (int32_t)(time_ms() - confirm_until) >= 0) {
        settings_revert_profile();
    }
}
