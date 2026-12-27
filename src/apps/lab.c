/* The GPU lab: a list of PicoGPU's demos. */
#include "apps.h"
#include "ui.h"

static const app_t *next_selected;

static void open_demo(lv_obj_t *row) { app_open((const app_t *)lv_obj_get_user_data(row)); }

void lab_select(const app_t *app) { next_selected = app; }

void lab_open(const app_t *app) {
    lv_obj_t *part = ui_screen(app), *first = NULL;
    lv_obj_add_flag(part, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scroll_dir(part, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(part, LV_SCROLLBAR_MODE_AUTO);

    const int cols = PART_W >= 800 ? 4 : PART_W >= 540 ? 3 : PART_W >= 360 ? 2 : 1;
    const int pad = PART_W < 400 ? 8 : 16;
    const int gap = PART_W < 400 ? 6 : 8;
    const int w = (PART_W - 2 * pad - (cols - 1) * gap) / cols;
    const int h = PART_H >= 360 ? 61 : 48;
    const int icon_sz = h >= 60 ? 40 : 32;
    const int tx = icon_sz + 14;

    for (int i = 0; i < lab_app_count; i++) {
        const app_t *a = &lab_apps[i];
        lv_obj_t *row = ui_card(part, pad + i % cols * (w + gap), 5 + i / cols * (h + gap), w, h);
        lv_obj_set_user_data(row, (void *)a);
        lv_obj_align(ui_icon(row, icon_sz, a->symbol, a->color), LV_ALIGN_LEFT_MID, 7, 0);
        lv_obj_align(ui_text(row, 14, a->name), LV_ALIGN_TOP_LEFT, tx, h >= 60 ? 11 : 6);
        lv_obj_t *about = ui_muted(row, 12, a->about);
        lv_obj_set_width(about, w - tx - 4);
        lv_label_set_long_mode(about, LV_LABEL_LONG_CLIP);
        lv_obj_align(about, LV_ALIGN_TOP_LEFT, tx, h >= 60 ? 32 : 25);
        ui_selectable(row, open_demo);
        if (a == next_selected) first = row;
    }
    next_selected = NULL;
    ui_show(part, true);
    ui_select(first);
}

void lab_close(void) {}
