#include "apps.h"
#include "platform.h"
#include "settings.h"
#include "ui.h"

enum { THEME, MUSIC, VOLUME, DITHER, ROWS };
static lv_obj_t *row[ROWS], *value[ROWS], *slider;

/* dir 0: pressed, goes round; otherwise a step to the left or right */
static void change(int which, int dir) {
    switch (which) {
        case THEME:  settings_set_dark(!settings.dark); break;
        case MUSIC:  settings_set_music((settings.music + (dir < 0 ? MUSIC_COUNT - 1 : 1)) % MUSIC_COUNT); break;
        case VOLUME: settings_set_volume(dir == 0 && settings.volume >= 100 ? 0 : settings.volume + (dir < 0 ? -10 : 10)); break;
        case DITHER: settings_set_dither(!settings.dither); break;
        default: break;
    }
}

static int which(const lv_obj_t *obj) {
    for (int i = 0; i < ROWS; i++) if (row[i] == obj) return i;
    return -1;
}

static void row_pressed(lv_obj_t *obj) { change(which(obj), 0); }

void settings_open(const app_t *app) {
    static const struct { const char *symbol, *name, *about; } text[ROWS] = {
        { LV_SYMBOL_EYE_OPEN, "Theme", "Dark or light" },
        { LV_SYMBOL_AUDIO, "Music", "What plays in the background" },
        { LV_SYMBOL_VOLUME_MAX, "Volume", "Over HDMI" },
        { LV_SYMBOL_IMAGE, "Dithering", "Finer shades, but a pattern of dots" },
    };
    lv_obj_t *part = ui_screen(app);
    for (int i = 0; i < ROWS; i++) {
        row[i] = ui_card(part, 90, 22 + i * 92, 460, 80);
        lv_obj_align(ui_icon(row[i], 44, text[i].symbol, 0x606080), LV_ALIGN_LEFT_MID, 16, 0);
        lv_obj_align(ui_text(row[i], 18, text[i].name), LV_ALIGN_TOP_LEFT, 78, 17);
        lv_obj_align(ui_muted(row[i], 12, text[i].about), LV_ALIGN_TOP_LEFT, 78, 45);
        value[i] = ui_text(row[i], 18, "");
        lv_obj_align(value[i], LV_ALIGN_RIGHT_MID, -24, 0);
        ui_selectable(row[i], row_pressed);
    }
    slider = ui_slider(row[VOLUME], 120);
    lv_obj_align(slider, LV_ALIGN_RIGHT_MID, -90, 0);
    settings_tick();
    ui_show(part, true);
}

void settings_close(void) {}

void settings_tick(void) {
    char percent[8];
    lv_snprintf(percent, sizeof percent, "%d %%", settings.volume);
    ui_set_text(value[THEME], settings.dark ? "Dark" : "Light");
    ui_set_text(value[MUSIC], music_names[settings.music]);
    ui_set_text(value[VOLUME], percent);
    ui_set_text(value[DITHER], settings.dither ? "On" : "Off");
    if (lv_slider_get_value(slider) != settings.volume) lv_slider_set_value(slider, settings.volume, LV_ANIM_OFF);
}

bool settings_key(app_key_t key) {
    const int i = which(ui_selected());
    if (i < 0 || (key != KEY_LEFT && key != KEY_RIGHT)) return false;
    change(i, key == KEY_LEFT ? -1 : 1);
    return true;
}
