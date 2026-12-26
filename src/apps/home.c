/* The home screen: time, how to reach the remote, all apps. */
#include "apps.h"
#include "clock.h"
#include "platform.h"
#include "remote.h"
#include "settings.h"
#include "ui.h"

#include <stdio.h>
#include <string.h>

static lv_obj_t *time_label, *date_label, *qr, *address, *network, *music;
static char shown_url[40];

static void open_app(lv_obj_t *tile) { app_open((const app_t *)lv_obj_get_user_data(tile)); }

static lv_obj_t *add_tile(lv_obj_t *part, const app_t *app, int x, int y, int w, int h) {
    lv_obj_t *t = ui_card(part, x, y, w, h);
    lv_obj_set_user_data(t, (void *)app);
    lv_obj_align(ui_icon(t, 48, app->symbol, app->color), LV_ALIGN_TOP_MID, 0, 10);
    lv_obj_align(ui_text(t, 14, app->name), LV_ALIGN_BOTTOM_MID, 0, -8);
    ui_selectable(t, open_app);
    return t;
}

void home_open(const app_t *selected) {
    lv_obj_t *part = ui_screen(NULL);
    lv_obj_align(ui_text(ui_bar(part), 18, "PicoGPU"), LV_ALIGN_LEFT_MID, 16, 0);
    music = ui_muted(ui_bar(part), 14, "");
    lv_obj_align(music, LV_ALIGN_RIGHT_MID, -46, 0);

    /* Left: the time and the way to the remote */
    lv_obj_t *left = ui_box(part, 16, 0, 200, PART_H);
    time_label = ui_text(left, 48, "--:--");
    lv_obj_align(time_label, LV_ALIGN_TOP_MID, 0, 8);
    date_label = ui_muted(left, 14, "");
    lv_obj_align(date_label, LV_ALIGN_TOP_MID, 0, 66);

    lv_obj_t *card = ui_card(left, 0, 100, 200, PART_H - 108);
    lv_obj_align(ui_muted(card, 12, "Remote control"), LV_ALIGN_TOP_MID, 0, 12);
    lv_obj_t *paper = ui_box(card, 0, 0, 164, 164);
    lv_obj_set_style_bg_opa(paper, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(paper, lv_color_white(), 0);
    lv_obj_set_style_radius(paper, 8, 0);
    lv_obj_align(paper, LV_ALIGN_TOP_MID, 0, 36);
    qr = lv_qrcode_create(paper);
    lv_qrcode_set_size(qr, 148);
    lv_qrcode_set_dark_color(qr, lv_color_hex(0x000040));
    lv_qrcode_set_light_color(qr, lv_color_white());
    lv_obj_center(qr);
    lv_obj_add_flag(qr, LV_OBJ_FLAG_HIDDEN);
    shown_url[0] = 0;
    address = ui_text(card, 18, "");
    lv_obj_align(address, LV_ALIGN_TOP_MID, 0, 214);
    network = ui_muted(card, 12, "");
    lv_obj_set_width(network, 184);
    lv_obj_set_style_text_align(network, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(network, LV_ALIGN_TOP_MID, 0, 244);

    /* Right: three columns, four rows */
    const int w = 124, h = 94, gap = 8, x0 = 240, y0 = 8;
    lv_obj_t *first = NULL;
    for (int i = 0; i < home_app_count; i++) {
        lv_obj_t *t = add_tile(part, &home_apps[i], x0 + i % 3 * (w + gap), y0 + i / 3 * (h + gap), w, h);
        if (&home_apps[i] == selected) first = t;
    }
    home_tick();
    ui_show(part, false);
    ui_select(first);
}

static void show_address(void) {
    remote_info_t r;
    remote_info(&r);
    char url[40], text[80];
    if (r.state == REMOTE_ONLINE) {
        lv_snprintf(url, sizeof url, "http://%s", r.ip);
        ui_set_text(address, r.ip);
        if (r.visitors) lv_snprintf(text, sizeof text, "%d connected", r.visitors);
        else lv_snprintf(text, sizeof text, "or %s", r.name);
        ui_set_text(network, text);
    } else {
        url[0] = 0;
        ui_set_text(address, r.state == REMOTE_OFF ? "No Wi-Fi" : "Connecting...");
        if (r.state == REMOTE_OFF) lv_snprintf(text, sizeof text, "See include/wifi_config.example.h");
        else lv_snprintf(text, sizeof text, "to %s", r.network);
        ui_set_text(network, text);
    }
    if (strcmp(url, shown_url) == 0) return;
    strcpy(shown_url, url);
    if (url[0]) {
        lv_qrcode_update(qr, url, (uint32_t)strlen(url));
        lv_obj_remove_flag(qr, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(qr, LV_OBJ_FLAG_HIDDEN);
    }
}

void home_tick(void) {
    static uint32_t next;
    if (shown_url[0] && (int32_t)(time_ms() - next) < 0) return;
    next = time_ms() + 200;
    show_address();
    char text[48];
    lv_snprintf(text, sizeof text, "%s %s", settings.music == MUSIC_OFF ? LV_SYMBOL_MUTE : LV_SYMBOL_AUDIO, music_names[settings.music]);
    ui_set_text(music, text);
    clock_time_t t;
    if (!clock_now(&t)) return;
    lv_snprintf(text, sizeof text, "%02d:%02d", t.hour, t.minute);
    ui_set_text(time_label, text);
    lv_snprintf(text, sizeof text, "%s, %d %s", clock_weekday(t.weekday), t.day, clock_month(t.month));
    ui_set_text(date_label, text);
}
