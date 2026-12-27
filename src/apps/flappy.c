/* A bird, pipes, and one button. */
#include "apps.h"
#include "audio.h"
#include "platform.h"
#include "ui.h"

#include <stdlib.h>

#define PIPES 2

typedef enum { READY, FLYING, OVER } state_t;
static state_t state;
static int field_h, ground_h, bird_x, bird_sz, pipe_w, apart, gap;
static float gravity, flap_v, speed, max_fall;
static float bird_y, fall;
static struct { float x; int gap; bool passed; lv_obj_t *top, *bottom; } pipe[PIPES];
static int score, best;
static uint32_t over_since;
static lv_obj_t *bird, *score_label, *message;

static int clamp_i(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

static lv_obj_t *block(lv_obj_t *parent, uint32_t color) {
    lv_obj_t *o = ui_box(parent, 0, 0, 10, 10);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(o, lv_color_hex(color), 0);
    return o;
}

static void place(void) {
    lv_obj_set_pos(bird, bird_x, (int)bird_y);
    for (int i = 0; i < PIPES; i++) {
        const int top = pipe[i].gap - gap / 2, bottom = pipe[i].gap + gap / 2;
        lv_obj_set_pos(pipe[i].top, (int)pipe[i].x, -12); /* only the corners at the gap are round */
        lv_obj_set_size(pipe[i].top, pipe_w, top + 12);
        lv_obj_set_pos(pipe[i].bottom, (int)pipe[i].x, bottom);
        lv_obj_set_size(pipe[i].bottom, pipe_w, field_h - bottom + 12);
    }
}

static void show_score(void) {
    char text[32];
    lv_snprintf(text, sizeof text, "%d", score);
    ui_set_text(score_label, text);
}

static void new_gap(int i) {
    int margin = (field_h - gap) / 6;
    if (margin < 10) margin = 10;
    int span = field_h - gap - 2 * margin;
    if (span < 1) span = 1;
    pipe[i].gap = gap / 2 + margin + rand() % span;
    pipe[i].passed = false;
}

static void start(void) {
    bird_y = (float)(field_h / 2 - bird_sz);
    fall = 0;
    score = 0;
    for (int i = 0; i < PIPES; i++) { pipe[i].x = (float)(PART_W + i * apart); new_gap(i); }
    show_score();
}

static void say(const char *text) {
    lv_label_set_text(message, text);
    lv_obj_remove_flag(message, LV_OBJ_FLAG_HIDDEN);
}

void flappy_open(const app_t *app) {
    lv_obj_t *part = ui_screen(app);
    ground_h = PART_H < 200 ? 14 : 24;
    field_h = PART_H - ground_h;
    bird_sz = clamp_i(field_h / 18, 12, 26);
    bird_x = clamp_i(PART_W / 5, 48, 220);
    pipe_w = clamp_i(PART_W / 12, 28, 72);
    gap = clamp_i(field_h * 33 / 100, 44, 180);
    apart = PART_W / 2 + pipe_w;
    if (apart < 160) apart = 160;
    const float sy = (float)field_h / 392.0f;
    const float sx = (float)PART_W / 640.0f;
    gravity = 0.35f * sy;
    flap_v = -5.8f * sy;
    max_fall = 9.0f * sy;
    speed = 3.0f * sx;

    lv_obj_t *sky = block(part, 0x40A0C0);
    lv_obj_set_size(sky, PART_W, PART_H);
    for (int i = 0; i < PIPES; i++) {
        pipe[i].top = block(sky, 0x20A000);
        pipe[i].bottom = block(sky, 0x20A000);
        lv_obj_set_style_radius(pipe[i].top, 10, 0);
        lv_obj_set_style_radius(pipe[i].bottom, 10, 0);
    }
    bird = block(sky, 0xFFC000);
    lv_obj_set_size(bird, bird_sz, bird_sz);
    lv_obj_set_style_radius(bird, LV_RADIUS_CIRCLE, 0);
    lv_obj_t *eye = block(bird, 0x000040);
    const int eye_sz = bird_sz >= 18 ? 5 : 3;
    lv_obj_set_size(eye, eye_sz, eye_sz);
    lv_obj_set_pos(eye, bird_sz * 6 / 10, bird_sz / 4);
    lv_obj_set_style_radius(eye, LV_RADIUS_CIRCLE, 0);
    lv_obj_t *ground = block(sky, 0x606000);
    lv_obj_set_pos(ground, 0, field_h);
    lv_obj_set_size(ground, PART_W, ground_h);
    score_label = ui_text(sky, PART_H >= 280 ? 48 : 24, "0");
    lv_obj_set_style_text_color(score_label, lv_color_white(), 0);
    lv_obj_align(score_label, LV_ALIGN_TOP_MID, 0, 8);
    message = ui_text(sky, PART_H >= 280 ? 24 : 14, "");
    lv_obj_set_style_text_color(message, lv_color_hex(0x000040), 0);
    lv_obj_set_style_text_align(message, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(message, LV_ALIGN_CENTER, 0, 16);
    best = platform_load("flappy", 0);
    state = READY;
    start();
    place();
    say("Flap to start");
    ui_show(part, true);
}

void flappy_close(void) {}

void flappy_tick(void) {
    if (state != FLYING) return;
    fall += gravity;
    if (fall > max_fall) fall = max_fall;
    bird_y += fall;
    bool hit = bird_y < 0 || bird_y > (float)(field_h - bird_sz);
    for (int i = 0; i < PIPES; i++) {
        pipe[i].x -= speed;
        if (pipe[i].x < -pipe_w) { pipe[i].x += (float)(PIPES * apart); new_gap(i); }
        if (bird_x + bird_sz > pipe[i].x && bird_x < pipe[i].x + pipe_w
            && (bird_y < (float)(pipe[i].gap - gap / 2) || bird_y + bird_sz > (float)(pipe[i].gap + gap / 2))) hit = true;
        if (!pipe[i].passed && pipe[i].x + pipe_w < bird_x) {
            pipe[i].passed = true;
            score++;
            show_score();
            sfx_play(SFX_POINT);
        }
    }
    place();
    if (!hit) return;
    state = OVER;
    over_since = time_ms();
    sfx_play(SFX_CRASH);
    if (score > best) platform_save("flappy", best = score);
    char text[64];
    lv_snprintf(text, sizeof text, "Best: %d\nFlap to try again", best);
    say(text);
}

bool flappy_key(app_key_t key) {
    if (key == KEY_BACK || key == KEY_HOME) return false;
    if (key != KEY_CLICK && key != KEY_OK && key != KEY_UP) return true;
    if (state == OVER && time_ms() - over_since < 500) return true; /* that was still meant for the bird */
    if (state != FLYING) {
        start();
        state = FLYING;
        lv_obj_add_flag(message, LV_OBJ_FLAG_HIDDEN);
    }
    fall = flap_v;
    sfx_play(SFX_FLAP);
    return true;
}
