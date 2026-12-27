#ifndef APPS_H
#define APPS_H
/* What apps.c needs from each app. */

#include "app.h"
#ifdef __cplusplus
extern "C" {
#endif

void home_open(const app_t *selected);
void home_tick(void);

void clock_app_open(const app_t *app);
void clock_app_close(void);
void clock_app_tick(void);
void clock_app_background(void);  /* the timer goes on; once per loop */

void notes_open(const app_t *app);
void notes_close(void);
bool notes_key(app_key_t key);
void notes_type(char c);

void settings_open(const app_t *app);
void settings_close(void);
void settings_tick(void);
bool settings_key(app_key_t key);

extern const app_t display_app;
void display_app_open(const app_t *app);
void display_app_close(void);
void display_app_tick(void);
bool display_app_key(app_key_t key);

void system_open(const app_t *app);
void system_close(void);
void system_tick(void);

void help_open(const app_t *app);
void help_close(void);
void help_tick(void);

void flappy_open(const app_t *app);
void flappy_close(void);
void flappy_tick(void);
bool flappy_key(app_key_t key);

void visual_open(const app_t *app);
void visual_close(void);
void visual_tick(void);
bool visual_key(app_key_t key);

void lab_open(const app_t *app);
void lab_close(void);
void lab_select(const app_t *app); /* what is selected when it opens the next time */

/* The demos of PicoGPU_Demo, see scenes/scene_app.cpp. arg: its number in lab_apps */
#define SLIDESHOW (-1)
void scene_open(const app_t *app);
void scene_close(void);
void scene_tick(void);
bool scene_key(app_key_t key);

/* A picture in every resolution, see scenes/screens.cpp */
void screens_open(const app_t *app);
void screens_close(void);
void screens_tick(void);
bool screens_key(app_key_t key);

#ifdef __cplusplus
}
#endif
#endif /* APPS_H */
