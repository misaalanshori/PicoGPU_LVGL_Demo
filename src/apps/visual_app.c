/* Water, pipes, landscape and raytracer: a small picture that the GPU stretches to
 * five times its size. */
#include "apps.h"
#include "audio.h"
#include "ui.h"
#include "visuals/visuals.h"

#include <string.h>

uint8_t water_pixel_buf[WATER_W * WATER_H * 2] __attribute__((aligned(4)));
lv_obj_t *img_water;

static int which;

uint32_t fast_rand(void) {
    static uint32_t seed = 0x12345678;
    seed = seed * 1103515245u + 12345u;
    return seed >> 8; /* the lowest bits repeat after a few numbers */
}

void visual_open(const app_t *app) {
    static const lv_image_dsc_t picture = {
        .header = { .magic = LV_IMAGE_HEADER_MAGIC, .cf = LV_COLOR_FORMAT_RGB565, .w = WATER_W, .h = WATER_H },
        .data_size = sizeof water_pixel_buf, .data = water_pixel_buf,
    };
    which = app->arg;
    memset(water_pixel_buf, 0, sizeof water_pixel_buf);
    if (which == 0) { memset(water_buf1, 0, sizeof water_buf1); memset(water_buf2, 0, sizeof water_buf2); }
    if (which == 1) init_pipes_game();

    lv_obj_t *part = ui_screen(app);
    img_water = lv_image_create(part);
    lv_image_set_src(img_water, &picture);
    int w = PART_W, h = w * WATER_H / WATER_W;
    if (h > PART_H) { h = PART_H; w = h * WATER_W / WATER_H; }
    lv_obj_set_size(img_water, w, h);
    lv_image_set_inner_align(img_water, LV_IMAGE_ALIGN_STRETCH);
    lv_obj_center(img_water);
    ui_show(part, true);
}

void visual_close(void) { img_water = NULL; }

void visual_tick(void) {
    if (lv_display_get_screen_prev(NULL)) return; /* still sliding in, and that should be smooth */
    switch (which) {
        case 0: update_water_simulation(); break;
        case 1: update_pipes_simulation(); break;
        case 2: update_terrain_simulation(); break;
        default: update_raytracer_simulation(); break;
    }
}

bool visual_key(app_key_t key) {
    if (key != KEY_CLICK && key != KEY_OK) return key != KEY_BACK && key != KEY_HOME;
    if (which == 0) trigger_water_splash();
    if (which == 1) init_pipes_game();
    sfx_play(SFX_POINT);
    return true;
}
