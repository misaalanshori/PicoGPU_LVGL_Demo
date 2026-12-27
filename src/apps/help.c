#include "apps.h"
#include "remote.h"
#include "ui.h"

#include <string.h>

static lv_obj_t *address;

static void line(lv_obj_t *card, int w, int y, const char *what, const char *effect) {
    lv_obj_set_pos(ui_text(card, 18, what), 20, y);
    lv_obj_t *l = ui_muted(card, 14, effect);
    lv_obj_set_width(l, w - 40);
    lv_obj_set_pos(l, 20, y + 26);
}

void help_open(const app_t *app) {
    lv_obj_t *part = ui_screen(app);
    const bool wide = PART_W >= 540;
    const int pad = wide ? 16 : 8;
    const int gap = 12;
    lv_obj_t *left, *right;
    int cw;

    if (wide) {
        cw = (PART_W - 2 * pad - gap) / 2;
        const int ch = PART_H - 24;
        left = ui_card(part, pad, 12, cw, ch);
        right = ui_card(part, pad + cw + gap, 12, cw, ch);
        lv_obj_add_flag(left, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_add_flag(right, LV_OBJ_FLAG_SCROLLABLE);
    } else {
        lv_obj_add_flag(part, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_scroll_dir(part, LV_DIR_VER);
        cw = PART_W - 2 * pad;
        left = ui_card(part, pad, 8, cw, 340);
        right = ui_card(part, pad, 356, cw, 340);
    }

    lv_obj_set_pos(ui_icon(left, 44, LV_SYMBOL_DOWN, 0xE06000), 20, 16);
    lv_obj_set_pos(ui_text(left, 24, "BOOT button"), 76, 24);
    line(left, cw, 82, "Click", "Selects the next thing. In a game or demo it does what the bottom line says.");
    line(left, cw, 166, "Hold", "Presses what is selected, or goes back if there is nothing to select.");
    line(left, cw, 250, "Keep holding", "Takes you home. Watch the bar at the bottom fill up.");

    lv_obj_set_pos(ui_icon(right, 44, LV_SYMBOL_WIFI, 0x0080C0), 20, 16);
    lv_obj_set_pos(ui_text(right, 24, "Web remote"), 76, 24);
    line(right, cw, 82, "Open", "");
    address = ui_text(right, 18, "");
    lv_obj_set_pos(address, 20, 108);
    line(right, cw, 166, "Or scan", "The code on the home screen, with a phone in the same Wi-Fi.");
    line(right, cw, 250, "Keyboard", "On a computer the arrow keys, Enter, Esc and Home work too. In the notes you can type.");
    help_tick();
    ui_show(part, true);
}

void help_close(void) {}

void help_tick(void) {
    remote_info_t r;
    remote_info(&r);
    char text[64];
    if (r.state == REMOTE_ONLINE) lv_snprintf(text, sizeof text, "http://%s", r.ip);
    else strcpy(text, "Wi-Fi is not connected");
    ui_set_text(address, text);
}
