/* Display settings page: switch between all 32 PicoGPU profiles, with a 15-second
 * confirmation countdown that automatically reverts if not confirmed. */
#include "apps.h"
#include "audio.h"
#include "display_profiles.h"
#include "platform.h"
#include "settings.h"
#include "ui.h"

#include <stdio.h>

static lv_obj_t *countdown_label;
static uint32_t last_secs;

static void profile_pressed(lv_obj_t *card) {
    const display_profile_t *p = (const display_profile_t *)lv_obj_get_user_data(card);
    if (!p) return;
    if (p->id == settings.profile && !settings_profile_confirming()) {
        ui_toast("Already active");
        return;
    }
    settings_try_profile(p->id);
}

static void revert_pressed(void) { settings_revert_profile(); }
static void keep_pressed(void) { settings_confirm_profile(); }

static void open_confirm(lv_obj_t *part) {
    const display_profile_t *p = display_profile_find(settings.profile);
    const display_profile_t *prev = display_profile_find(settings_previous_profile());
    const bool compact = PART_H < 210 || PART_W < 360;
    int cw = PART_W - 24;
    if (cw > 440) cw = 440;
    const int ch = compact ? LV_MIN(PART_H - 8, 126) : LV_MIN(PART_H - 24, 210);
    lv_obj_t *card = ui_card(part, (PART_W - cw) / 2, (PART_H - ch) / 2, cw, ch);

    lv_obj_t *title = ui_text(card, compact ? 14 : 24, "Keep display settings?");
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, compact ? 8 : 18);

    char info[96];
    if (p && prev) lv_snprintf(info, sizeof info, "%s  (%s)", p->label, p->detail);
    else lv_snprintf(info, sizeof info, "%dx%d", SCREEN_W, SCREEN_H);
    lv_obj_t *sub = ui_muted(card, compact ? 12 : 14, info);
    lv_obj_set_width(sub, cw - 24);
    lv_obj_set_style_text_align(sub, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_long_mode(sub, LV_LABEL_LONG_CLIP);
    lv_obj_align(sub, LV_ALIGN_TOP_MID, 0, compact ? 28 : 56);

    countdown_label = ui_text(card, compact ? 14 : 18, "");
    lv_obj_set_style_text_color(countdown_label, lv_color_hex(ui.accent), 0);
    lv_obj_align(countdown_label, LV_ALIGN_TOP_MID, 0, compact ? 50 : 92);
    last_secs = 0xFFFFFFFFu;

    const int bw = compact ? LV_MIN((cw - 36) / 2, 116) : 132;
    const int bh = compact ? 32 : 38;
    const int bgap = compact ? 12 : 20;
    const int row_w = 2 * bw + bgap;
    lv_obj_t *row = ui_box(card, (cw - row_w) / 2, ch - bh - (compact ? 8 : 20), row_w, bh);

    /* Revert is focused first so an accidental press on a blank screen never locks it in. */
    lv_obj_t *revert_btn = ui_button(row, bw, "Revert", revert_pressed);
    lv_obj_set_height(revert_btn, bh);
    lv_obj_t *keep_btn = ui_button(row, bw, "Keep", keep_pressed);
    lv_obj_set_height(keep_btn, bh);
    lv_obj_set_x(keep_btn, bw + bgap);

    display_app_tick();
    ui_show(part, true);
    ui_select(revert_btn);
}

static void open_list(lv_obj_t *part) {
    countdown_label = NULL;
    lv_obj_add_flag(part, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scroll_dir(part, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(part, LV_SCROLLBAR_MODE_AUTO);

    const bool compact = PART_H < 260 || PART_W < 400;
    const int pad = compact ? 6 : 12;
    int cw = PART_W - 2 * pad;
    if (cw > 580) cw = 580;
    const int x0 = (PART_W - cw) / 2;
    const int rh = compact ? 42 : 56;
    const int gap = compact ? 4 : 6;

    lv_obj_t *active_card = NULL;
    for (int i = 0; i < display_profile_count; i++) {
        const display_profile_t *p = &display_profiles[i];
        const bool active = p->id == settings.profile;
        lv_obj_t *card = ui_card(part, x0, pad + i * (rh + gap), cw, rh);
        lv_obj_set_user_data(card, (void *)p);

        lv_obj_t *name = ui_text(card, compact ? 14 : 18, p->label);
        lv_obj_align(name, LV_ALIGN_TOP_LEFT, compact ? 10 : 16, compact ? 4 : 7);

        lv_obj_t *detail = ui_muted(card, 12, p->detail);
        lv_obj_set_width(detail, cw - (compact ? 84 : 112));
        lv_label_set_long_mode(detail, LV_LABEL_LONG_CLIP);
        lv_obj_align(detail, LV_ALIGN_BOTTOM_LEFT, compact ? 10 : 16, compact ? -4 : -7);

        char tag[16];
        if (active) lv_snprintf(tag, sizeof tag, LV_SYMBOL_OK " Active");
        else lv_snprintf(tag, sizeof tag, "0x%02X", (unsigned)p->id);
        lv_obj_t *badge = active ? ui_text(card, compact ? 12 : 14, tag) : ui_muted(card, compact ? 12 : 14, tag);
        if (active) lv_obj_set_style_text_color(badge, lv_color_hex(ui.accent), 0);
        lv_obj_align(badge, LV_ALIGN_RIGHT_MID, compact ? -10 : -16, 0);

        ui_selectable(card, profile_pressed);
        if (active) active_card = card;
    }

    ui_show(part, true);
    ui_select(active_card);
}

void display_app_open(const app_t *app) {
    lv_obj_t *part = ui_screen(app);
    if (settings_profile_confirming()) open_confirm(part);
    else open_list(part);
}

void display_app_close(void) {
    countdown_label = NULL;
}

void display_app_tick(void) {
    if (!countdown_label || !settings_profile_confirming()) return;
    const uint32_t secs = (settings_profile_confirm_ms() + 999u) / 1000u;
    if (secs == last_secs) return;
    last_secs = secs;
    char text[40];
    lv_snprintf(text, sizeof text, "Reverting in %u s...", (unsigned)secs);
    ui_set_text(countdown_label, text);
}

bool display_app_key(app_key_t key) {
    if (settings_profile_confirming() && key == KEY_BACK) {
        sfx_play(SFX_BACK);
        settings_revert_profile();
        return true;
    }
    return false;
}
