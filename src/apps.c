/* The apps, opening and closing them, and the commands of the remote. */
#include "app.h"
#include "apps/apps.h"
#include "audio.h"
#include "clock.h"
#include "remote.h"
#include "settings.h"
#include "ui.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const app_t home_apps[] = {
    { "clock",     "Clock",      "Time and timers",          LV_SYMBOL_BELL,      0xE06000, .open = clock_app_open, .close = clock_app_close, .tick = clock_app_tick },
    { "notes",     "Notes",      "Type from your phone",     LV_SYMBOL_EDIT,      0xC0A000, .open = notes_open, .close = notes_close, .key = notes_key, .type = notes_type },
    { "settings",  "Settings",   "Look and sound",           LV_SYMBOL_SETTINGS,  0x606080, .open = settings_open, .close = settings_close, .tick = settings_tick, .key = settings_key },
    { "system",    "System",     "What is going on inside",  LV_SYMBOL_CHARGE,    0x008080, .open = system_open, .close = system_close, .tick = system_tick },
    { "flappy",    "Flappy",     "Through the pipes",        LV_SYMBOL_UP,        0x20A000, .action = "flap", .on_press = true, .open = flappy_open, .close = flappy_close, .tick = flappy_tick, .key = flappy_key },
    { "water",     "Water",      "A pool in the rain",       LV_SYMBOL_TINT,      0x0080C0, .action = "splash", .open = visual_open, .close = visual_close, .tick = visual_tick, .key = visual_key, .arg = 0 },
    { "pipes",     "Pipes",      "The old screensaver",      LV_SYMBOL_SHUFFLE,   0xE02080, .action = "start again", .open = visual_open, .close = visual_close, .tick = visual_tick, .key = visual_key, .arg = 1 },
    { "landscape", "Landscape",  "A flight over hills",      LV_SYMBOL_IMAGE,     0x008000, .action = "beep", .open = visual_open, .close = visual_close, .tick = visual_tick, .key = visual_key, .arg = 2 },
    { "raytracer", "Raytracer",  "Mirrors and glass",        LV_SYMBOL_EYE_OPEN,  0x8040C0, .action = "beep", .open = visual_open, .close = visual_close, .tick = visual_tick, .key = visual_key, .arg = 3 },
    { "help",      "Help",       "Button and remote",        LV_SYMBOL_KEYBOARD,  0x4080C0, .open = help_open, .close = help_close, .tick = help_tick },
};
const int home_app_count = sizeof home_apps / sizeof home_apps[0];

static const app_t *current;
static bool changed = true;

const app_t *app_current(void) { return current; }
void app_changed(void) { changed = true; }

const app_t *app_find(const char *id) {
    for (int i = 0; i < home_app_count; i++) if (strcmp(home_apps[i].id, id) == 0) return &home_apps[i];
    return NULL;
}

static void leave(void) {
    const app_t *old = current;
    current = NULL;
    if (old && old->close) old->close();
}

void app_open(const app_t *app) {
    if (app == current) return;
    leave();
    current = app;
    app->open(app);
    printf("[app] %s\r\n", app->id);
    changed = true;
}

static void go_home(const app_t *selected) {
    leave();
    home_open(selected);
    printf("[app] home\r\n");
    changed = true;
}

void app_key(app_key_t key) {
    const app_t *const app = current;
    changed = true;
    if (key == KEY_HOME || (key == KEY_BACK && app)) {
        if (!app) return;
        sfx_play(SFX_BACK);
        go_home(app);
        return;
    }
    if (app && app->key && app->key(key)) return;
    switch (key) {
        case KEY_UP:    if (ui_select_towards(0, -1)) sfx_play(SFX_MOVE); break;
        case KEY_DOWN:  if (ui_select_towards(0, 1)) sfx_play(SFX_MOVE); break;
        case KEY_LEFT:  if (ui_select_towards(-1, 0)) sfx_play(SFX_MOVE); break;
        case KEY_RIGHT: if (ui_select_towards(1, 0)) sfx_play(SFX_MOVE); break;
        case KEY_CLICK: ui_select_next(); sfx_play(SFX_MOVE); break;
        case KEY_OK:    sfx_play(SFX_OPEN); ui_press_selected(); break;
        default: break;
    }
}

/*---------------------------------------------------------------------------
 * Commands
 *--------------------------------------------------------------------------*/
static const char *const key_names[KEY_COUNT] = { "up", "down", "left", "right", "ok", "back", "home", "click" };

void app_command(const char *line) {
    char word[16];
    int used = 0;
    if (sscanf(line, "%15s%n", word, &used) != 1) return;
    const char *rest = line + used + (line[used] == ' ');
    const int number = atoi(rest);

    if (strcmp(word, "key") == 0) {
        for (int k = 0; k < KEY_COUNT; k++) if (strcmp(rest, key_names[k]) == 0) app_key((app_key_t)k);
    } else if (strcmp(word, "app") == 0) {
        const app_t *app = app_find(rest);
        if (app) { sfx_play(SFX_OPEN); app_open(app); }
    } else if (strcmp(word, "text") == 0) {
        /* Typing starts the notes if the app has no use for it */
        if (!current || !current->type) app_open(app_find("notes"));
        for (; *rest; rest++) {
            char c = *rest;
            if (c == '\\' && rest[1]) { c = *++rest; c = c == 'n' ? '\n' : c == 'b' ? '\b' : c; }
            current->type(c);
        }
    } else if (strcmp(word, "state") == 0) {
        app_changed();
    } else if (strcmp(word, "music") == 0) {
        settings_set_music(number);
    } else if (strcmp(word, "volume") == 0) {
        settings_set_volume(number);
    } else if (strcmp(word, "dark") == 0) {
        settings_set_dark(number != 0);
    } else if (strcmp(word, "dither") == 0) {
        settings_set_dither(number != 0);
    } else if (strcmp(word, "time") == 0) {
        int y, mo, d, h, mi, s;
        if (sscanf(rest, "%d-%d-%d %d:%d:%d", &y, &mo, &d, &h, &mi, &s) == 6 && clock_set(y, mo, d, h, mi, s)) ui_toast("The clock is set");
    }
}

/*---------------------------------------------------------------------------
 * What the web page needs to know. Nothing in here comes from outside, so there is
 * nothing to escape.
 *--------------------------------------------------------------------------*/
static const char *list_as_json(void) {
    static char json[4096];
    int n = snprintf(json, sizeof json, "[");
    for (int i = 0; i < home_app_count; i++) {
        const app_t *a = &home_apps[i];
        n += snprintf(json + n, sizeof json - (size_t)n, "%s{\"id\":\"%s\",\"name\":\"%s\",\"about\":\"%s\",\"color\":\"#%06x\",\"lab\":%d}",
                      i ? "," : "", a->id, a->name, a->about, (unsigned)a->color, 0);
    }
    snprintf(json + n, sizeof json - (size_t)n, "]");
    return json;
}

static void publish(void) {
    char json[320];
    const app_t *a = current;
    clock_time_t t;
    snprintf(json, sizeof json, "{\"app\":\"%s\",\"name\":\"%s\",\"action\":\"%s\",\"types\":%d,\"music\":%d,\"volume\":%d,\"dark\":%d,\"dither\":%d,\"auto\":%d,\"clock\":%d}",
             a ? a->id : "", a ? a->name : "Home", a && a->action ? a->action : "", a && a->type, settings.music, settings.volume,
             settings.dark, settings.dither, 0, clock_now(&t));
    remote_publish(json);
}

void apps_start(void) {
    remote_start(list_as_json());
    home_open(NULL);
}

void app_tick(void) {
    static uint32_t slow;
    if (current && current->tick) current->tick();
    if (!current) home_tick();
    if (++slow % 10 == 0) ui_tick();
    if (changed) { changed = false; publish(); }
}
