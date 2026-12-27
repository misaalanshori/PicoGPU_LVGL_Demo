/* A sheet of paper for what somebody types on the web page or in the serial monitor. */
#include "apps.h"
#include "platform.h"
#include "ui.h"

static lv_obj_t *paper;

void notes_open(const app_t *app) {
    const int pad = PART_H < 240 ? 8 : 16;
    lv_obj_t *part = ui_screen(app), *card = ui_card(part, pad, pad / 2, PART_W - 2 * pad, PART_H - pad);
    paper = lv_textarea_create(card);
    lv_obj_remove_style_all(paper);
    lv_obj_set_pos(paper, pad, pad);
    lv_obj_set_size(paper, PART_W - 4 * pad, PART_H - 3 * pad);
    lv_obj_set_style_text_font(paper, PART_H < 240 ? &lv_font_montserrat_14 : &lv_font_montserrat_18, 0);
    lv_obj_add_style(paper, &ui_muted_style, LV_PART_TEXTAREA_PLACEHOLDER);
    lv_obj_add_style(paper, &ui_cursor_style, LV_PART_CURSOR);
    lv_textarea_set_placeholder_text(paper, "Type with the web remote or in the serial monitor");
    lv_textarea_set_max_length(paper, 2000);
    ui_show(part, true);
}

void notes_close(void) { paper = NULL; }

bool notes_key(app_key_t key) {
    switch (key) {
        case KEY_UP:    lv_textarea_cursor_up(paper); return true;
        case KEY_DOWN:  lv_textarea_cursor_down(paper); return true;
        case KEY_LEFT:  lv_textarea_cursor_left(paper); return true;
        case KEY_RIGHT: lv_textarea_cursor_right(paper); return true;
        case KEY_OK:    lv_textarea_add_char(paper, '\n'); return true;
        default:        return false;
    }
}

/* Characters, and the usual sequences of a terminal: ESC [ A to D, ESC [ 3 ~ */
void notes_type(char c) {
    static int escape;
    static char before;
    if (escape == 1) { escape = c == '[' ? 2 : 0; return; }
    if (escape == 2) {
        escape = 0;
        if (c >= 'A' && c <= 'D') notes_key(c == 'A' ? KEY_UP : c == 'B' ? KEY_DOWN : c == 'C' ? KEY_RIGHT : KEY_LEFT);
        else if (c == '3') escape = 3;
        return;
    }
    if (escape == 3) { escape = 0; if (c == '~') lv_textarea_delete_char_forward(paper); return; }
    if (c == 27) escape = 1;
    else if (c == 8) lv_textarea_delete_char(paper);
    else if (c == 127) lv_textarea_delete_char_forward(paper);
    else if (c == '\r' || (c == '\n' && before != '\r')) lv_textarea_add_char(paper, '\n');
    else if (c >= 32 && c < 127) lv_textarea_add_char(paper, (uint32_t)c);
    before = c;
}
