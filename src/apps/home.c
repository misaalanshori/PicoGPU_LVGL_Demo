/* The home screen: time, how to reach the remote, all apps. */
#include "apps.h"
#include "clock.h"
#include "platform.h"
#include "remote.h"
#include "settings.h"
#include "ui.h"

#include <stdio.h>
#include <string.h>

static lv_obj_t *time_label, *date_label, *qr, *address, *network, *music, *bar_clock;
static char shown_url[40];

static void open_app(lv_obj_t *tile) { app_open((const app_t *)lv_obj_get_user_data(tile)); }

static lv_obj_t *add_tile(lv_obj_t *parent, const app_t *app, int x, int y, int w, int h, bool compact) {
    lv_obj_t *t = ui_card(parent, x, y, w, h);
    lv_obj_set_user_data(t, (void *)app);
    const int icon_sz = compact ? 30 : (h >= 84 ? 48 : 36);
    lv_obj_align(ui_icon(t, icon_sz, app->symbol, app->color), LV_ALIGN_TOP_MID, 0, compact ? 5 : (h >= 84 ? 10 : 6));
    lv_obj_align(ui_text(t, compact ? 12 : 14, app->name), LV_ALIGN_BOTTOM_MID, 0, compact ? -4 : -8);
    ui_selectable(t, open_app);
    return t;
}

void home_open(const app_t *selected) {
    lv_obj_t *part = ui_screen(NULL);
    const bool small_bar = SCREEN_H < 300;
    lv_obj_align(ui_text(ui_bar(part), small_bar ? 14 : 18, "PicoGPU"), LV_ALIGN_LEFT_MID, small_bar ? 10 : 16, 0);
    music = ui_muted(ui_bar(part), small_bar ? 12 : 14, "");
    lv_obj_align(music, LV_ALIGN_RIGHT_MID, small_bar ? -34 : -46, 0);

    time_label = date_label = qr = address = network = bar_clock = NULL;
    shown_url[0] = 0;

    lv_obj_t *first = NULL;
    if (PART_W >= 600 && PART_H >= 280) {
        /* Desktop layout: left clock + remote QR card, right app grid */
        const int pad = PART_W >= 800 ? 20 : 16;
        const int left_w = 200;
        const bool tall = PART_H >= 380;
        lv_obj_t *left = ui_box(part, pad, 0, left_w, PART_H);
        time_label = ui_text(left, tall ? 48 : 24, "--:--");
        lv_obj_align(time_label, LV_ALIGN_TOP_MID, 0, tall ? 8 : 4);
        date_label = ui_muted(left, tall ? 14 : 12, "");
        lv_obj_align(date_label, LV_ALIGN_TOP_MID, 0, tall ? 66 : 34);

        const int card_y = tall ? 100 : 56;
        const int card_h = PART_H - card_y - 8;
        lv_obj_t *card = ui_card(left, 0, card_y, left_w, card_h);
        lv_obj_align(ui_muted(card, 12, "Remote control"), LV_ALIGN_TOP_MID, 0, 8);
        int paper_sz = card_h - 102;
        if (paper_sz > 164) paper_sz = 164;
        if (paper_sz < 80) paper_sz = 80;
        const int paper_y = 28;
        lv_obj_t *paper = ui_box(card, 0, 0, paper_sz, paper_sz);
        lv_obj_set_style_bg_opa(paper, LV_OPA_COVER, 0);
        lv_obj_set_style_bg_color(paper, lv_color_white(), 0);
        lv_obj_set_style_radius(paper, 8, 0);
        lv_obj_align(paper, LV_ALIGN_TOP_MID, 0, paper_y);
        qr = lv_qrcode_create(paper);
        lv_qrcode_set_size(qr, paper_sz - 16);
        lv_qrcode_set_dark_color(qr, lv_color_hex(0x000040));
        lv_qrcode_set_light_color(qr, lv_color_white());
        lv_obj_center(qr);
        lv_obj_add_flag(qr, LV_OBJ_FLAG_HIDDEN);

        address = ui_text(card, tall ? 18 : 14, "");
        lv_obj_align(address, LV_ALIGN_TOP_MID, 0, paper_y + paper_sz + 8);
        network = ui_muted(card, 12, "");
        lv_obj_set_width(network, left_w - 16);
        lv_obj_set_style_text_align(network, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_align(network, LV_ALIGN_TOP_MID, 0, paper_y + paper_sz + (tall ? 34 : 28));

        const int x0 = pad + left_w + (PART_W >= 800 ? 20 : 16);
        const int grid_w = PART_W - x0 - pad;
        const int cols = PART_W >= 1200 ? 5 : 4;
        const int rows = (home_app_count + cols - 1) / cols;
        const int gap = 8;
        const int w = (grid_w - (cols - 1) * gap) / cols;
        int h = (PART_H - 16 - (rows - 1) * gap) / rows;
        if (h > 112) h = 112;
        if (h < 68) h = 68;
        lv_obj_t *grid = ui_box(part, x0, 0, grid_w, PART_H);
        lv_obj_add_flag(grid, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_scroll_dir(grid, LV_DIR_VER);
        lv_obj_set_scrollbar_mode(grid, LV_SCROLLBAR_MODE_AUTO);
        for (int i = 0; i < home_app_count; i++) {
            lv_obj_t *t = add_tile(grid, &home_apps[i], i % cols * (w + gap), 8 + i / cols * (h + gap), w, h, false);
            if (&home_apps[i] == selected) first = t;
        }
    } else {
        /* Compact scrollable grid for small profiles (320x180..512x384) */
        bar_clock = ui_text(ui_bar(part), 12, "");
        lv_obj_align(bar_clock, LV_ALIGN_CENTER, 0, 0);
        lv_obj_add_flag(part, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_scroll_dir(part, LV_DIR_VER);
        lv_obj_set_scrollbar_mode(part, LV_SCROLLBAR_MODE_AUTO);
        const int pad = 6, gap = 6;
        const int cols = PART_W >= 420 ? 4 : 3;
        const int w = (PART_W - 2 * pad - (cols - 1) * gap) / cols;
        const int h = PART_H < 200 ? 56 : 70;
        for (int i = 0; i < home_app_count; i++) {
            lv_obj_t *t = add_tile(part, &home_apps[i], pad + i % cols * (w + gap), pad + i / cols * (h + gap), w, h, h < 64);
            if (&home_apps[i] == selected) first = t;
        }
    }
    home_tick();
    ui_show(part, false);
    ui_select(first);
}

static void show_address(void) {
    if (!address || !network || !qr) return;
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
    if ((shown_url[0] || !qr) && (int32_t)(time_ms() - next) < 0) return;
    next = time_ms() + 200;
    show_address();
    char text[48];
    lv_snprintf(text, sizeof text, "%s %s", settings.music == MUSIC_OFF ? LV_SYMBOL_MUTE : LV_SYMBOL_AUDIO, music_names[settings.music]);
    ui_set_text(music, text);
    clock_time_t t;
    if (!clock_now(&t)) return;
    lv_snprintf(text, sizeof text, "%02d:%02d", t.hour, t.minute);
    ui_set_text(time_label, text);
    ui_set_text(bar_clock, text);
    lv_snprintf(text, sizeof text, "%s, %d %s", clock_weekday(t.weekday), t.day, clock_month(t.month));
    ui_set_text(date_label, text);
}
