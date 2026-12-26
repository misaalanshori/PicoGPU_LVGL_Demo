#ifndef VISUALS_H
#define VISUALS_H
/* The four moving pictures. Each update computes the next one in water_pixel_buf. */

#include "lvgl.h"
#include <stdbool.h>
#include <stdint.h>

#define WATER_W 128
#define WATER_H 72

extern uint8_t water_pixel_buf[WATER_W * WATER_H * 2]; /* RGB565 */
extern lv_obj_t *img_water;                            /* shows it; NULL: nothing to do */
uint32_t fast_rand(void);

/* Water */
extern int16_t water_buf1[WATER_W * WATER_H], water_buf2[WATER_W * WATER_H];
void update_water_simulation(void);
void trigger_water_splash(void);

/* Pipes */
void init_pipes_game(void);
void update_pipes_simulation(void);

/* Landscape */
void update_terrain_simulation(void);

/* Raytracer */
void update_raytracer_simulation(void);

static inline uint16_t shade_color_rgb565(uint16_t color, uint32_t scale_256) {
    uint32_t r = (color >> 11) & 0x1F, g = (color >> 5) & 0x3F, b = color & 0x1F;
    r = (r * scale_256) >> 8;
    g = (g * scale_256) >> 8;
    b = (b * scale_256) >> 8;
    return (uint16_t)((r << 11) | (g << 5) | b);
}

#endif /* VISUALS_H */
