#ifndef UI_H
#define UI_H
/* The look of the program, and what is selected on the screen. */

#include "app.h"
#include "lvgl.h"
#include "platform.h"

/* The screen has 8 levels of red and green and 4 of blue. Of these colors
 * (multiples of 0x20 and 0x40) nothing is lost. */
typedef struct {
    uint32_t bg, card, selected, text, muted, accent, track;
} ui_palette_t;
extern ui_palette_t ui;

/* For parts of widgets. They follow the theme. */
extern lv_style_t ui_muted_style, ui_track_style, ui_accent_style, ui_cursor_style;

void ui_start(bool dark);
void ui_set_dark(bool dark);

/* A screen with a title bar and a line of help. Returns the part in between, PART_W x
 * PART_H, without padding. It becomes visible with ui_show(). `app` NULL: no title. */
#define SCREEN_W (platform_screen_w())
#define SCREEN_H (platform_screen_h())
#define UI_BAR   (SCREEN_H < 300 ? 26 : 36)
#define UI_HINT  (SCREEN_H < 300 ? 20 : 28)
#define PART_W   SCREEN_W
#define PART_H   (SCREEN_H - UI_BAR - UI_HINT)
lv_obj_t *ui_screen(const app_t *app);
void ui_show(lv_obj_t *part, bool forward);
void ui_set_rebuild(bool on);        /* true: ui_show() replaces screen without animation */
void ui_resolution_changed(void);    /* re-align persistent overlays after profile change */
/* Fill the title bar with something of your own, like the home screen does */
lv_obj_t *ui_bar(lv_obj_t *part);

/* Building blocks. Text has the size 12, 14, 18, 24 or 48. */
lv_obj_t *ui_box(lv_obj_t *parent, int x, int y, int w, int h);  /* invisible */
lv_obj_t *ui_card(lv_obj_t *parent, int x, int y, int w, int h);
lv_obj_t *ui_text(lv_obj_t *parent, int size, const char *text);
lv_obj_t *ui_muted(lv_obj_t *parent, int size, const char *text);
lv_obj_t *ui_icon(lv_obj_t *parent, int size, const char *symbol, uint32_t color);
lv_obj_t *ui_button(lv_obj_t *parent, int w, const char *text, void (*pressed)(void)); /* its label is child 0 */
lv_obj_t *ui_slider(lv_obj_t *parent, int w);
void ui_set_text(lv_obj_t *label, const char *text); /* does nothing if it says that already */

/* Things that can be selected, in this order. `pressed` may be NULL. */
void ui_selectable(lv_obj_t *obj, void (*pressed)(lv_obj_t *obj));
lv_obj_t *ui_selected(void);         /* NULL: there is nothing to select */
void ui_select(lv_obj_t *obj);
void ui_select_next(void);
bool ui_select_towards(int dx, int dy);
void ui_press_selected(void);
bool ui_has_choice(void);            /* false: only the way back can be selected */

/* While the button is held: how far it is, 0 to 100, and what happens on release */
void ui_hold(int percent, const char *what);

void ui_toast(const char *text);
void ui_tick(void);                  /* a few times per second: clock and Wi-Fi in the title bar */

#endif /* UI_H */
