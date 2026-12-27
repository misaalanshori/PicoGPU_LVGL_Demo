#include "apps.h"
#include "display_profiles.h"
#include "platform.h"
#include "settings.h"
#include "ui.h"

enum { THEME, MUSIC, VOLUME, DITHER, DISPLAY_ROW, ROWS };
static lv_obj_t *row[ROWS], *value[ROWS], *slider;

/* dir 0: pressed, goes round; otherwise a step to the left or right */
static void change(int which, int dir) {
    switch (which) {
        case THEME:  settings_set_dark(!settings.dark); break;
        case MUSIC:  settings_set_music((settings.music + (dir < 0 ? MUSIC_COUNT - 1 : 1)) % MUSIC_COUNT); break;
        case VOLUME: settings_set_volume(dir == 0 && settings.volume >= 100 ? 0 : settings.volume + (dir < 0 ? -10 : 10)); break;
        case DITHER: settings_set_dither(!settings.dither); break;
        case DISPLAY_ROW:
            if (dir == 0) app_open(&display_app);
            break;
        default: break;
    }
}

static int which(const lv_obj_t *obj) {
    for (int i = 0; i < ROWS; i++) if (row[i] == obj) return i;
    return -1;
}

static void row_pressed(lv_obj_t *obj) { change(which(obj), 0); }

void settings_open(const app_t *app) {
    static const struct { const char *symbol, *name, *about; uint32_t color; } text[ROWS] = {
        { LV_SYMBOL_EYE_OPEN,   "Theme",     "Dark or light",                        0x606080 },
        { LV_SYMBOL_AUDIO,      "Music",     "What plays in the background",         0x606080 },
        { LV_SYMBOL_VOLUME_MAX, "Volume",    "Over HDMI",                            0x606080 },
        { LV_SYMBOL_IMAGE,      "Dithering", "Finer shades, but a pattern of dots",  0x606080 },
        { LV_SYMBOL_VIDEO,      "Display",   "Resolution and color profile",         0x0080C0 },
    };
    lv_obj_t *part = ui_screen(app);
    lv_obj_add_flag(part, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scroll_dir(part, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(part, LV_SCROLLBAR_MODE_AUTO);

    const bool compact = PART_H < 340 || PART_W < 420;
    const int pad = compact ? 6 : 12;
    int cw = PART_W - 2 * pad;
    if (cw > 520) cw = 520;
    const int x0 = (PART_W - cw) / 2;
    const int rh = compact ? 52 : 70;
    const int gap = compact ? 6 : 8;
    const int icon_sz = compact ? 32 : 42;
    const int tx = icon_sz + (compact ? 18 : 28);

    for (int i = 0; i < ROWS; i++) {
        row[i] = ui_card(part, x0, pad + i * (rh + gap), cw, rh);
        lv_obj_align(ui_icon(row[i], icon_sz, text[i].symbol, text[i].color), LV_ALIGN_LEFT_MID, compact ? 10 : 14, 0);
        lv_obj_align(ui_text(row[i], compact ? 14 : 18, text[i].name), LV_ALIGN_TOP_LEFT, tx, compact ? 7 : 12);
        lv_obj_t *about = ui_muted(row[i], 12, text[i].about);
        lv_obj_set_width(about, cw - tx - (compact ? 90 : 160));
        lv_label_set_long_mode(about, LV_LABEL_LONG_CLIP);
        lv_obj_align(about, LV_ALIGN_BOTTOM_LEFT, tx, compact ? -6 : -11);
        value[i] = ui_text(row[i], compact ? 14 : 18, "");
        lv_obj_align(value[i], LV_ALIGN_RIGHT_MID, compact ? -12 : -20, 0);
        ui_selectable(row[i], row_pressed);
    }
    const int sw = compact ? 64 : 110;
    slider = ui_slider(row[VOLUME], sw);
    lv_obj_align(slider, LV_ALIGN_RIGHT_MID, compact ? -66 : -86, 0);
    settings_tick();
    ui_show(part, true);
}

void settings_close(void) {}

void settings_tick(void) {
    char percent[8], prof[32];
    lv_snprintf(percent, sizeof percent, "%d %%", settings.volume);
    const display_profile_t *p = display_profile_find(settings.profile);
    lv_snprintf(prof, sizeof prof, "%s " LV_SYMBOL_RIGHT, p ? p->label : "?");
    ui_set_text(value[THEME], settings.dark ? "Dark" : "Light");
    ui_set_text(value[MUSIC], music_names[settings.music]);
    ui_set_text(value[VOLUME], percent);
    ui_set_text(value[DITHER], settings.dither ? "On" : "Off");
    ui_set_text(value[DISPLAY_ROW], prof);
    if (lv_slider_get_value(slider) != settings.volume) lv_slider_set_value(slider, settings.volume, LV_ANIM_OFF);
}

bool settings_key(app_key_t key) {
    const int i = which(ui_selected());
    if (i < 0 || (key != KEY_LEFT && key != KEY_RIGHT)) return false;
    change(i, key == KEY_LEFT ? -1 : 1);
    return true;
}
