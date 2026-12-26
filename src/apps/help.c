#include "apps.h"
#include "remote.h"
#include "ui.h"

#include <string.h>

static lv_obj_t *address;

static void line(lv_obj_t *card, int y, const char *what, const char *effect) {
    lv_obj_set_pos(ui_text(card, 18, what), 24, y);
    lv_obj_t *l = ui_muted(card, 14, effect);
    lv_obj_set_width(l, 250);
    lv_obj_set_pos(l, 24, y + 26);
}

void help_open(const app_t *app) {
    lv_obj_t *part = ui_screen(app);
    lv_obj_t *left = ui_card(part, 16, 12, 298, PART_H - 24);
    lv_obj_set_pos(ui_icon(left, 48, LV_SYMBOL_DOWN, 0xE06000), 24, 20);
    lv_obj_set_pos(ui_text(left, 24, "BOOT button"), 84, 30);
    line(left, 92, "Click", "Selects the next thing. In a game or demo it does what the bottom line says.");
    line(left, 176, "Hold", "Presses what is selected, or goes back if there is nothing to select.");
    line(left, 260, "Keep holding", "Takes you home. Watch the bar at the bottom fill up.");

    lv_obj_t *right = ui_card(part, 326, 12, 298, PART_H - 24);
    lv_obj_set_pos(ui_icon(right, 48, LV_SYMBOL_WIFI, 0x0080C0), 24, 20);
    lv_obj_set_pos(ui_text(right, 24, "Web remote"), 84, 30);
    line(right, 92, "Open", "");
    address = ui_text(right, 18, "");
    lv_obj_set_pos(address, 24, 118);
    line(right, 176, "Or scan", "The code on the home screen, with a phone in the same Wi-Fi.");
    line(right, 260, "Keyboard", "On a computer the arrow keys, Enter, Esc and Home work too. In the notes you can type.");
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
