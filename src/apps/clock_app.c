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
    lv_obj_t *left = ui_card(part, 16, 12, 298, PART_H - 24);
    time_label = ui_text(left, 48, "--:--");
    lv_obj_align(time_label, LV_ALIGN_CENTER, 0, -30);
    date_label = ui_muted(left, 18, "The clock is not set");
    lv_obj_align(date_label, LV_ALIGN_CENTER, 0, 24);

    lv_obj_t *right = ui_card(part, 326, 12, 298, PART_H - 24);
    arc = lv_arc_create(right);
    lv_obj_remove_style_all(arc);
    lv_obj_set_size(arc, 216, 216);
    lv_obj_align(arc, LV_ALIGN_TOP_MID, 0, 24);
    lv_obj_add_style(arc, &ui_track_style, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(arc, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_add_style(arc, &ui_accent_style, LV_PART_INDICATOR);
    lv_arc_set_bg_angles(arc, 0, 360);
    lv_arc_set_rotation(arc, 270);
    lv_arc_set_range(arc, 0, 1000);
    mode_label = ui_muted(right, 14, "");
    lv_obj_align(mode_label, LV_ALIGN_TOP_MID, 0, 86);
    left_label = ui_text(right, 48, "");
    lv_obj_align(left_label, LV_ALIGN_TOP_MID, 0, 104);

    lv_obj_t *row = ui_box(right, 11, PART_H - 24 - 54, 276, 40);
    start_button = ui_button(row, 90, "Start", start_pressed);
    lv_obj_t *reset = ui_button(row, 80, "Reset", reset_pressed);
    lv_obj_set_x(reset, 98);
    lv_obj_t *change = ui_button(row, 90, "Change", mode_pressed);
    lv_obj_set_x(change, 186);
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
