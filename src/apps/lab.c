/* The GPU lab: a list of PicoGPU's demos. */
#include "apps.h"
#include "ui.h"

static const app_t *next_selected;

static void open_demo(lv_obj_t *row) { app_open((const app_t *)lv_obj_get_user_data(row)); }

void lab_select(const app_t *app) { next_selected = app; }

void lab_open(const app_t *app) {
    lv_obj_t *part = ui_screen(app), *first = NULL;
    const int w = 197, h = 61, gap = 8, x0 = 16, y0 = 5;
    for (int i = 0; i < lab_app_count; i++) {
        const app_t *a = &lab_apps[i];
        lv_obj_t *row = ui_card(part, x0 + i % 3 * (w + gap), y0 + i / 3 * (h + gap), w, h);
        lv_obj_set_user_data(row, (void *)a);
        lv_obj_align(ui_icon(row, 40, a->symbol, a->color), LV_ALIGN_LEFT_MID, 9, 0);
        lv_obj_align(ui_text(row, 14, a->name), LV_ALIGN_TOP_LEFT, 58, 12);
        lv_obj_t *about = ui_muted(row, 12, a->about);
        lv_obj_align(about, LV_ALIGN_TOP_LEFT, 58, 33);
        ui_selectable(row, open_demo);
        if (a == next_selected) first = row;
    }
    next_selected = NULL;
    ui_show(part, true);
    ui_select(first);
}

void lab_close(void) {}
