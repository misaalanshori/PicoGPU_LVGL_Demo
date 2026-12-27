#include "ui.h"
#include "clock.h"
#include "platform.h"
#include "remote.h"

#include <string.h>

static const ui_palette_t dark_palette  = { .bg = 0x000040, .card = 0x202040, .selected = 0x404080, .text = 0xFFFFFF, .muted = 0xA0A0C0, .accent = 0xFFC000, .track = 0x404080 };
static const ui_palette_t light_palette = { .bg = 0xC0C0C0, .card = 0xFFFFFF, .selected = 0xFFE080, .text = 0x000040, .muted = 0x606080, .accent = 0xE06000, .track = 0xC0C0C0 };
ui_palette_t ui;

static lv_style_t screen_style, bar_style, card_style, selected_style, button_style, button_selected_style;
static lv_style_t knob_style, toast_style;
lv_style_t ui_muted_style, ui_track_style, ui_accent_style, ui_cursor_style;
static lv_obj_t *toast;
static uint32_t toast_until;
static bool rebuilding;

/* What a screen knows, in its user data */
typedef struct {
    lv_group_t *group;
    lv_obj_t *bar, *clock, *wifi, *hint, *hold;
    char usual_hint[96];
} screen_t;

static screen_t *screen_of(lv_obj_t *obj) { return (screen_t *)lv_obj_get_user_data(lv_obj_get_screen(obj)); }
static screen_t *current(void) { return (screen_t *)lv_obj_get_user_data(lv_screen_active()); }
static lv_color_t color(uint32_t c) { return lv_color_hex(c); }

/*---------------------------------------------------------------------------
 * Look
 *--------------------------------------------------------------------------*/
static void set_colors(void) {
    lv_style_set_bg_color(&screen_style, color(ui.bg));
    lv_style_set_text_color(&screen_style, color(ui.text));
    lv_style_set_bg_color(&bar_style, color(ui.card));
    lv_style_set_bg_color(&card_style, color(ui.card));
    lv_style_set_bg_color(&selected_style, color(ui.selected));
    lv_style_set_border_color(&selected_style, color(ui.accent));
    lv_style_set_bg_color(&button_style, color(ui.selected));
    lv_style_set_bg_color(&button_selected_style, color(ui.accent));
    lv_style_set_text_color(&button_selected_style, color(0x000040));
    lv_style_set_text_color(&ui_muted_style, color(ui.muted));
    lv_style_set_bg_color(&ui_track_style, color(ui.track));
    lv_style_set_bg_color(&ui_accent_style, color(ui.accent));
    lv_style_set_arc_color(&ui_accent_style, color(ui.accent));
    lv_style_set_arc_color(&ui_track_style, color(ui.track));
    lv_style_set_bg_color(&knob_style, color(ui.text));
    lv_style_set_border_color(&ui_cursor_style, color(ui.accent));
    lv_style_set_bg_color(&toast_style, color(ui.accent));
}

void ui_start(bool dark) {
    lv_style_t *const all[] = { &screen_style, &bar_style, &card_style, &selected_style, &button_style, &button_selected_style,
                                &ui_muted_style, &ui_track_style, &ui_accent_style, &knob_style, &ui_cursor_style, &toast_style };
    for (size_t i = 0; i < sizeof all / sizeof all[0]; i++) lv_style_init(all[i]);

    lv_style_set_bg_opa(&screen_style, LV_OPA_COVER);
    lv_style_set_text_font(&screen_style, &lv_font_montserrat_14);
    lv_style_set_bg_opa(&bar_style, LV_OPA_COVER);
    lv_style_set_bg_opa(&card_style, LV_OPA_COVER);
    lv_style_set_radius(&card_style, 12);
    /* Everyone has the border, so nothing moves when it becomes visible */
    lv_style_set_border_width(&card_style, 3);
    lv_style_set_border_opa(&card_style, LV_OPA_TRANSP);
    lv_style_set_border_opa(&selected_style, LV_OPA_COVER);
    lv_style_set_bg_opa(&button_style, LV_OPA_COVER);
    lv_style_set_radius(&button_style, 18);
    lv_style_set_bg_opa(&ui_track_style, LV_OPA_COVER);
    lv_style_set_radius(&ui_track_style, LV_RADIUS_CIRCLE);
    lv_style_set_arc_width(&ui_track_style, 14);
    lv_style_set_arc_width(&ui_accent_style, 14);
    lv_style_set_arc_rounded(&ui_accent_style, true);
    lv_style_set_bg_opa(&ui_accent_style, LV_OPA_COVER);
    lv_style_set_radius(&ui_accent_style, LV_RADIUS_CIRCLE);
    lv_style_set_bg_opa(&knob_style, LV_OPA_COVER);
    lv_style_set_radius(&knob_style, LV_RADIUS_CIRCLE);
    lv_style_set_pad_all(&knob_style, 5);
    lv_style_set_border_width(&ui_cursor_style, 2);
    lv_style_set_border_side(&ui_cursor_style, LV_BORDER_SIDE_LEFT);
    lv_style_set_anim_duration(&ui_cursor_style, 500);
    lv_style_set_bg_opa(&toast_style, LV_OPA_COVER);
    lv_style_set_text_color(&toast_style, color(0x000040));
    lv_style_set_radius(&toast_style, 18);
    lv_style_set_pad_hor(&toast_style, 18);
    lv_style_set_pad_ver(&toast_style, 9);
    ui_set_dark(dark);

    toast = lv_label_create(lv_layer_top());
    lv_obj_add_style(toast, &toast_style, 0);
    lv_obj_align(toast, LV_ALIGN_BOTTOM_MID, 0, -UI_HINT - 12);
    lv_obj_add_flag(toast, LV_OBJ_FLAG_HIDDEN);
}

void ui_set_dark(bool dark) {
    ui = dark ? dark_palette : light_palette;
    set_colors();
    lv_obj_report_style_change(NULL);
}

/*---------------------------------------------------------------------------
 * Building blocks
 *--------------------------------------------------------------------------*/
static const lv_font_t *font(int size) {
    return size <= 12 ? &lv_font_montserrat_12 : size <= 14 ? &lv_font_montserrat_14 : size <= 18 ? &lv_font_montserrat_18
         : size <= 24 ? &lv_font_montserrat_24 : &lv_font_montserrat_48;
}

lv_obj_t *ui_box(lv_obj_t *parent, int x, int y, int w, int h) {
    lv_obj_t *o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_size(o, w, h);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE);
    return o;
}

lv_obj_t *ui_card(lv_obj_t *parent, int x, int y, int w, int h) {
    lv_obj_t *o = ui_box(parent, x, y, w, h);
    lv_obj_add_style(o, &card_style, 0);
    return o;
}

lv_obj_t *ui_text(lv_obj_t *parent, int size, const char *text) {
    lv_obj_t *l = lv_label_create(parent);
    lv_obj_set_style_text_font(l, font(size), 0);
    lv_label_set_text(l, text);
    return l;
}

lv_obj_t *ui_muted(lv_obj_t *parent, int size, const char *text) {
    lv_obj_t *l = ui_text(parent, size, text);
    lv_obj_add_style(l, &ui_muted_style, 0);
    return l;
}

lv_obj_t *ui_icon(lv_obj_t *parent, int size, const char *symbol, uint32_t c) {
    lv_obj_t *o = ui_box(parent, 0, 0, size, size);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(o, color(c), 0);
    lv_obj_set_style_radius(o, size / 4, 0);
    lv_obj_t *l = ui_text(o, size >= 44 ? 24 : 18, symbol);
    lv_obj_set_style_text_color(l, lv_color_white(), 0);
    lv_obj_center(l);
    return o;
}

static void plain_pressed(lv_obj_t *obj) {
    void (*pressed)(void) = (void (*)(void))lv_obj_get_user_data(obj);
    if (pressed) pressed();
}

lv_obj_t *ui_button(lv_obj_t *parent, int w, const char *text, void (*pressed)(void)) {
    lv_obj_t *o = ui_box(parent, 0, 0, w, 38);
    lv_obj_add_style(o, &button_style, 0);
    lv_obj_add_style(o, &button_selected_style, LV_STATE_FOCUSED);
    lv_obj_set_user_data(o, (void *)pressed);
    lv_obj_center(ui_text(o, 14, text));
    ui_selectable(o, plain_pressed);
    lv_obj_remove_style(o, &selected_style, LV_STATE_FOCUSED);
    return o;
}

lv_obj_t *ui_slider(lv_obj_t *parent, int w) {
    lv_obj_t *s = lv_slider_create(parent);
    lv_obj_remove_style_all(s);
    lv_obj_set_size(s, w, 10);
    lv_obj_add_style(s, &ui_track_style, LV_PART_MAIN);
    lv_obj_add_style(s, &ui_accent_style, LV_PART_INDICATOR);
    lv_obj_add_style(s, &knob_style, LV_PART_KNOB);
    return s;
}

void ui_set_text(lv_obj_t *label, const char *text) {
    if (label && strcmp(lv_label_get_text(label), text) != 0) lv_label_set_text(label, text);
}

/*---------------------------------------------------------------------------
 * Screens
 *--------------------------------------------------------------------------*/
static void screen_deleted(lv_event_t *e) {
    screen_t *s = (screen_t *)lv_event_get_user_data(e);
    lv_group_delete(s->group);
    lv_free(s);
}

static void back_pressed(void) { app_key(KEY_BACK); }

lv_obj_t *ui_screen(const app_t *app) {
    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_remove_style_all(scr);
    lv_obj_add_style(scr, &screen_style, 0);
    lv_obj_remove_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
    screen_t *s = (screen_t *)lv_malloc_zeroed(sizeof *s);
    s->group = lv_group_create();
    lv_obj_set_user_data(scr, s);
    lv_obj_add_event_cb(scr, screen_deleted, LV_EVENT_DELETE, s);

    const bool small = SCREEN_H < 300;
    s->bar = ui_box(scr, 0, 0, SCREEN_W, UI_BAR);
    lv_obj_add_style(s->bar, &bar_style, 0);
    s->wifi = ui_muted(s->bar, small ? 12 : 14, LV_SYMBOL_WIFI);
    lv_obj_align(s->wifi, LV_ALIGN_RIGHT_MID, small ? -10 : -16, 0);
    if (app) {
        s->clock = ui_text(s->bar, small ? 12 : 14, "");
        lv_obj_align(s->clock, LV_ALIGN_RIGHT_MID, small ? -32 : -46, 0);
        lv_obj_t *title = ui_text(s->bar, small ? 14 : 18, app->name);
        lv_obj_align(title, LV_ALIGN_LEFT_MID, small ? 48 : 64, 0);
    }

    lv_obj_t *part = ui_box(scr, 0, UI_BAR, PART_W, PART_H);

    lv_obj_t *foot = ui_box(scr, 0, SCREEN_H - UI_HINT, SCREEN_W, UI_HINT);
    s->hold = ui_box(foot, 0, 0, 0, UI_HINT);
    lv_obj_add_style(s->hold, &ui_track_style, 0);
    lv_obj_set_style_radius(s->hold, 0, 0);
    s->hint = ui_muted(foot, 12, "");
    lv_obj_center(s->hint);
    if (app && app->action) lv_snprintf(s->usual_hint, sizeof s->usual_hint, "Click: %s   " LV_SYMBOL_BULLET "   Hold: back", app->action);
    else if (!app) lv_snprintf(s->usual_hint, sizeof s->usual_hint, "Click: next   " LV_SYMBOL_BULLET "   Hold: open");
    return part;
}

/* The way back is selectable too, after everything else */
static void add_back_button(lv_obj_t *part) {
    screen_t *s = screen_of(part);
    const bool small = SCREEN_H < 300;
    lv_obj_t *b = ui_button(s->bar, small ? 32 : 40, LV_SYMBOL_LEFT, back_pressed);
    lv_obj_set_height(b, small ? 22 : 28);
    lv_obj_align(b, LV_ALIGN_LEFT_MID, small ? 8 : 12, 0);
}

lv_obj_t *ui_bar(lv_obj_t *part) { return screen_of(part)->bar; }

void ui_set_rebuild(bool on) { rebuilding = on; }

void ui_resolution_changed(void) {
    if (toast) lv_obj_align(toast, LV_ALIGN_BOTTOM_MID, 0, -UI_HINT - (SCREEN_H < 300 ? 6 : 12));
}

void ui_show(lv_obj_t *part, bool forward) {
    screen_t *s = screen_of(part);
    lv_obj_t *old = lv_screen_active();
    const bool first = lv_obj_get_user_data(old) == NULL || rebuilding;
    if (s->clock) add_back_button(part);
    if (!s->usual_hint[0]) {
        lv_snprintf(s->usual_hint, sizeof s->usual_hint, lv_group_get_obj_count(s->group) > 1
                    ? "Click: next   " LV_SYMBOL_BULLET "   Hold: select   " LV_SYMBOL_BULLET "   Keep holding: home" : "Hold: back");
    }
    lv_label_set_text(s->hint, s->usual_hint);
    if (lv_group_get_obj_count(s->group) > 0) lv_group_focus_obj(lv_group_get_obj_by_index(s->group, 0));
    lv_obj_t *scr = lv_obj_get_screen(part);
    if (first) { lv_screen_load(scr); if (old && old != scr) lv_obj_delete(old); }
    else lv_screen_load_anim(scr, forward ? LV_SCR_LOAD_ANIM_MOVE_LEFT : LV_SCR_LOAD_ANIM_MOVE_RIGHT, 180, 0, true);
    ui_tick();
}

/*---------------------------------------------------------------------------
 * What is selected
 *--------------------------------------------------------------------------*/
typedef void (*pressed_t)(lv_obj_t *);
static void click_cb(lv_event_t *e) {
    pressed_t pressed = (pressed_t)lv_event_get_user_data(e);
    pressed((lv_obj_t *)lv_event_get_current_target(e));
}

void ui_selectable(lv_obj_t *obj, void (*pressed)(lv_obj_t *obj)) {
    lv_obj_add_style(obj, &selected_style, LV_STATE_FOCUSED);
    lv_group_add_obj(screen_of(obj)->group, obj);
    if (pressed) lv_obj_add_event_cb(obj, click_cb, LV_EVENT_CLICKED, (void *)pressed);
}

lv_obj_t *ui_selected(void) {
    screen_t *s = current();
    return s ? lv_group_get_focused(s->group) : NULL;
}

void ui_select(lv_obj_t *obj) {
    if (!obj) return;
    lv_group_focus_obj(obj);
    lv_obj_scroll_to_view_recursive(obj, LV_ANIM_OFF);
}

void ui_select_next(void) {
    screen_t *s = current();
    if (!s) return;
    lv_group_focus_next(s->group);
    lv_obj_t *o = lv_group_get_focused(s->group);
    if (o) lv_obj_scroll_to_view_recursive(o, LV_ANIM_OFF);
}

/* The nearest one in this direction; rather one that is straight ahead */
bool ui_select_towards(int dx, int dy) {
    screen_t *s = current();
    lv_obj_t *from = ui_selected(), *best = NULL;
    if (!from) return false;
    lv_area_t a;
    lv_obj_get_coords(from, &a);
    int least = INT32_MAX;
    for (uint32_t i = 0; i < lv_group_get_obj_count(s->group); i++) {
        lv_obj_t *o = lv_group_get_obj_by_index(s->group, i);
        if (o == from) continue;
        lv_area_t b;
        lv_obj_get_coords(o, &b);
        const int ahead  = dx ? dx * ((b.x1 + b.x2) - (a.x1 + a.x2)) / 2 : dy * ((b.y1 + b.y2) - (a.y1 + a.y2)) / 2;
        /* how far beside it is: 0 if the two overlap */
        const int aside  = dx ? LV_MAX3(0, b.y1 - a.y2, a.y1 - b.y2) : LV_MAX3(0, b.x1 - a.x2, a.x1 - b.x2);
        const int center = dx ? LV_ABS((b.y1 + b.y2) - (a.y1 + a.y2)) / 2 : LV_ABS((b.x1 + b.x2) - (a.x1 + a.x2)) / 2;
        const int cost   = ahead + 4 * aside + center / 2;
        if (ahead > 4 && cost < least) { least = cost; best = o; }
    }
    ui_select(best);
    return best != NULL;
}

bool ui_has_choice(void) { screen_t *s = current(); return s && lv_group_get_obj_count(s->group) > 1; }

void ui_press_selected(void) {
    lv_obj_t *o = ui_selected();
    if (o) lv_obj_send_event(o, LV_EVENT_CLICKED, NULL);
}

/*---------------------------------------------------------------------------
 * Now and then
 *--------------------------------------------------------------------------*/
void ui_hold(int percent, const char *what) {
    screen_t *s = current();
    if (!s) return;
    lv_obj_set_width(s->hold, SCREEN_W * percent / 100);
    ui_set_text(s->hint, what ? what : s->usual_hint);
}

void ui_toast(const char *text) {
    lv_label_set_text(toast, text);
    lv_obj_remove_flag(toast, LV_OBJ_FLAG_HIDDEN);
    toast_until = time_ms() + 2500;
}

void ui_tick(void) {
    if (!lv_obj_has_flag(toast, LV_OBJ_FLAG_HIDDEN) && (int32_t)(time_ms() - toast_until) >= 0) lv_obj_add_flag(toast, LV_OBJ_FLAG_HIDDEN);

    screen_t *s = current();
    if (!s) return;
    remote_info_t r;
    remote_info(&r);
    if (s->wifi) lv_obj_set_style_text_opa(s->wifi, r.state == REMOTE_ONLINE ? LV_OPA_COVER : LV_OPA_30, 0);
    clock_time_t t;
    char text[16] = "";
    if (clock_now(&t)) lv_snprintf(text, sizeof text, "%02d:%02d", t.hour, t.minute);
    ui_set_text(s->clock, text);
}
