/* The time, and a timer for work, breaks, or a stopwatch. It goes on when the app is
 * closed. */
#include "apps.h"
#include "audio.h"
#include "clock.h"
#include "platform.h"
#include "ui.h"

typedef enum { WORK, BREAK, STOPWATCH, MODES } timer_mode_t;
static const char *const mode_names[MODES] = { "Work", "Break", "Stopwatch" };
static const int mode_minutes[MODES] = { 25, 5, 0 };

static timer_mode_t mode;
static bool running;
static uint32_t used_ms, last;   /* time on the timer, and the last look at it */
static lv_obj_t *time_label, *date_label, *arc, *left_label, *mode_label, *start_button;

static uint32_t total_ms(void) { return (uint32_t)mode_minutes[mode] * 60000u; }

void clock_app_background(void) {
    const uint32_t now = time_ms();
    if (running) used_ms += now - last;
    last = now;
    if (running && mode != STOPWATCH && used_ms >= total_ms()) {
        running = false;
        used_ms = total_ms();
        sfx_play(SFX_DONE);
        ui_toast(mode == WORK ? "Time for a break" : "Back to work");
    }
}

static void start_pressed(void) {
    if (!running && mode != STOPWATCH && used_ms >= total_ms()) used_ms = 0;
    running = !running;
}
static void reset_pressed(void) { running = false; used_ms = 0; }
static void mode_pressed(void) { reset_pressed(); mode = (timer_mode_t)((mode + 1) % MODES); }

void clock_app_open(const app_t *app) {
    lv_obj_t *part = ui_screen(app);
    const bool wide = PART_W >= 500 && PART_H >= 240;
    const int pad = PART_W < 400 ? 8 : 16;
    const int gap = 12;
    lv_obj_t *left, *right;
    int rw, rh;

    if (wide) {
        const int cw = (PART_W - 2 * pad - gap) / 2;
        const int ch = PART_H - 24;
        left = ui_card(part, pad, 12, cw, ch);
        right = ui_card(part, pad + cw + gap, 12, cw, ch);
        rw = cw;
        rh = ch;
    } else {
        lv_obj_add_flag(part, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_scroll_dir(part, LV_DIR_VER);
        const int cw = PART_W - 2 * pad;
        const int lh = PART_H < 180 ? 70 : 96;
        rh = PART_H < 180 ? 150 : 210;
        left = ui_card(part, pad, 6, cw, lh);
        right = ui_card(part, pad, lh + 14, cw, rh);
        rw = cw;
    }

    const int big_font = (wide && PART_H >= 320) ? 48 : 24;
    time_label = ui_text(left, big_font, "--:--");
    lv_obj_align(time_label, LV_ALIGN_CENTER, 0, wide ? -26 : -12);
    date_label = ui_muted(left, wide ? 18 : 12, "The clock is not set");
    lv_obj_align(date_label, LV_ALIGN_CENTER, 0, wide ? 24 : 14);

    int arc_d = rh - 86;
    if (arc_d > rw - 32) arc_d = rw - 32;
    if (arc_d > 216) arc_d = 216;
    if (arc_d < 76) arc_d = 76;
    const int arc_y = (rh - 54 - arc_d) / 2;

    arc = lv_arc_create(right);
    lv_obj_remove_style_all(arc);
    lv_obj_set_size(arc, arc_d, arc_d);
    lv_obj_align(arc, LV_ALIGN_TOP_MID, 0, arc_y > 6 ? arc_y : 6);
    lv_obj_add_style(arc, &ui_track_style, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(arc, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_add_style(arc, &ui_accent_style, LV_PART_INDICATOR);
    lv_arc_set_bg_angles(arc, 0, 360);
    lv_arc_set_rotation(arc, 270);
    lv_arc_set_range(arc, 0, 1000);
    const int cy = (arc_y > 6 ? arc_y : 6) + arc_d / 2;
    mode_label = ui_muted(right, arc_d >= 160 ? 14 : 12, "");
    lv_obj_align(mode_label, LV_ALIGN_TOP_MID, 0, cy - (arc_d >= 160 ? 38 : 22));
    left_label = ui_text(right, arc_d >= 180 ? 48 : 24, "");
    lv_obj_align(left_label, LV_ALIGN_TOP_MID, 0, cy - (arc_d >= 180 ? 20 : 8));

    int bw = (rw - 36) / 3;
    if (bw > 94) bw = 94;
    if (bw < 64) bw = 64;
    const int bgap = 6;
    const int row_w = 3 * bw + 2 * bgap;
    lv_obj_t *row = ui_box(right, (rw - row_w) / 2, rh - 48, row_w, 40);
    start_button = ui_button(row, bw, "Start", start_pressed);
    lv_obj_t *reset = ui_button(row, bw, "Reset", reset_pressed);
    lv_obj_set_x(reset, bw + bgap);
    lv_obj_t *change = ui_button(row, bw, "Change", mode_pressed);
    lv_obj_set_x(change, 2 * (bw + bgap));
    clock_app_tick();
    ui_show(part, true);
}

void clock_app_tick(void) {
    char text[48];
    clock_time_t t;
    if (clock_now(&t)) {
        lv_snprintf(text, sizeof text, "%02d:%02d:%02d", t.hour, t.minute, t.second);
        ui_set_text(time_label, text);
        lv_snprintf(text, sizeof text, "%s, %d %s %d", clock_weekday(t.weekday), t.day, clock_month(t.month), t.year);
        ui_set_text(date_label, text);
    }
    const uint32_t s = mode == STOPWATCH ? used_ms / 1000 : (total_ms() - used_ms + 999) / 1000;
    lv_snprintf(text, sizeof text, "%02u:%02u", (unsigned)(s / 60), (unsigned)(s % 60));
    ui_set_text(left_label, text);
    ui_set_text(mode_label, mode_names[mode]);
    ui_set_text(lv_obj_get_child(start_button, 0), running ? "Pause" : used_ms ? "Go on" : "Start");
    const int part = mode == STOPWATCH ? (int)(used_ms / 60 % 1000) : (int)((uint64_t)(total_ms() - used_ms) * 1000 / total_ms());
    if (lv_arc_get_value(arc) != part) lv_arc_set_value(arc, part);
}

void clock_app_close(void) {}
