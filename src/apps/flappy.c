/* A bird, pipes, and one button. */
#include "apps.h"
#include "audio.h"
#include "platform.h"
#include "ui.h"

#include <stdlib.h>

#define GROUND 24
#define FIELD_H (PART_H - GROUND)
#define BIRD_X 120
#define BIRD 22
#define PIPE_W 56
#define PIPES 2
#define APART 348           /* from one pipe to the next */
#define GAP 128
#define GRAVITY 0.35f       /* pixels per tick, per tick */
#define FLAP (-5.8f)
#define SPEED 3.0f

typedef enum { READY, FLYING, OVER } state_t;
static state_t state;
static float bird_y, fall;
static struct { float x; int gap; bool passed; lv_obj_t *top, *bottom; } pipe[PIPES];
static int score, best;
static uint32_t over_since;
static lv_obj_t *bird, *score_label, *message;

static lv_obj_t *block(lv_obj_t *parent, uint32_t color) {
    lv_obj_t *o = ui_box(parent, 0, 0, 10, 10);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(o, lv_color_hex(color), 0);
    return o;
}

static void place(void) {
    lv_obj_set_pos(bird, BIRD_X, (int)bird_y);
    for (int i = 0; i < PIPES; i++) {
        const int top = pipe[i].gap - GAP / 2, bottom = pipe[i].gap + GAP / 2;
        lv_obj_set_pos(pipe[i].top, (int)pipe[i].x, -12); /* only the corners at the gap are round */
        lv_obj_set_size(pipe[i].top, PIPE_W, top + 12);
        lv_obj_set_pos(pipe[i].bottom, (int)pipe[i].x, bottom);
        lv_obj_set_size(pipe[i].bottom, PIPE_W, FIELD_H - bottom + 12);
    }
}

static void show_score(void) {
    char text[32];
    lv_snprintf(text, sizeof text, "%d", score);
    ui_set_text(score_label, text);
}

static void new_gap(int i) {
    pipe[i].gap = GAP / 2 + 40 + rand() % (FIELD_H - GAP - 80);
    pipe[i].passed = false;
}

static void start(void) {
    bird_y = FIELD_H / 2 - BIRD;
    fall = 0;
    score = 0;
    for (int i = 0; i < PIPES; i++) { pipe[i].x = (float)(PART_W + i * APART); new_gap(i); }
    show_score();
}

static void say(const char *text) {
    lv_label_set_text(message, text);
    lv_obj_remove_flag(message, LV_OBJ_FLAG_HIDDEN);
}

void flappy_open(const app_t *app) {
    lv_obj_t *part = ui_screen(app);
    lv_obj_t *sky = block(part, 0x40A0C0);
    lv_obj_set_size(sky, PART_W, PART_H);
    for (int i = 0; i < PIPES; i++) {
        pipe[i].top = block(sky, 0x20A000);
        pipe[i].bottom = block(sky, 0x20A000);
        lv_obj_set_style_radius(pipe[i].top, 10, 0);
        lv_obj_set_style_radius(pipe[i].bottom, 10, 0);
    }
    bird = block(sky, 0xFFC000);
    lv_obj_set_size(bird, BIRD, BIRD);
    lv_obj_set_style_radius(bird, LV_RADIUS_CIRCLE, 0);
    lv_obj_t *eye = block(bird, 0x000040);
    lv_obj_set_size(eye, 5, 5);
    lv_obj_set_pos(eye, 13, 6);
    lv_obj_set_style_radius(eye, LV_RADIUS_CIRCLE, 0);
    lv_obj_t *ground = block(sky, 0x606000);
    lv_obj_set_pos(ground, 0, FIELD_H);
    lv_obj_set_size(ground, PART_W, GROUND);
    score_label = ui_text(sky, 48, "0");
    lv_obj_set_style_text_color(score_label, lv_color_white(), 0);
    lv_obj_align(score_label, LV_ALIGN_TOP_MID, 0, 12);
    message = ui_text(sky, 24, "");
    lv_obj_set_style_text_color(message, lv_color_hex(0x000040), 0);
    lv_obj_set_style_text_align(message, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(message, LV_ALIGN_CENTER, 0, 20);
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
    fall += GRAVITY;
    if (fall > 9) fall = 9;
    bird_y += fall;
    bool hit = bird_y < 0 || bird_y > FIELD_H - BIRD;
    for (int i = 0; i < PIPES; i++) {
        pipe[i].x -= SPEED;
        if (pipe[i].x < -PIPE_W) { pipe[i].x += PIPES * APART; new_gap(i); }
        if (BIRD_X + BIRD > pipe[i].x && BIRD_X < pipe[i].x + PIPE_W
            && (bird_y < (float)(pipe[i].gap - GAP / 2) || bird_y + BIRD > (float)(pipe[i].gap + GAP / 2))) hit = true;
        if (!pipe[i].passed && pipe[i].x + PIPE_W < BIRD_X) {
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
    fall = FLAP;
    sfx_play(SFX_FLAP);
    return true;
}
