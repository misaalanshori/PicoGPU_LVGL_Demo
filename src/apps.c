/* The apps, opening and closing them, and the commands of the remote. */
#include "app.h"
#include "apps/apps.h"
#include "audio.h"
#include "clock.h"
#include "display_profiles.h"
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
    { "screens",   "Screens",    "28 resolutions",           LV_SYMBOL_VIDEO,     0xC000C0, .action = "next", .open = screens_open, .close = screens_close, .tick = screens_tick, .fast = true, .key = screens_key },
    { "lab",       "GPU Lab",    "18 demos of PicoGPU",      LV_SYMBOL_DIRECTORY, 0xC02000, .open = lab_open, .close = lab_close },
    { "slideshow", "Slideshow",  "All demos in turn",        LV_SYMBOL_PLAY,      0x0040C0, .action = "next", .open = scene_open, .close = scene_close, .tick = scene_tick, .key = scene_key, .arg = SLIDESHOW },
    { "help",      "Help",       "Button and remote",        LV_SYMBOL_KEYBOARD,  0x4080C0, .open = help_open, .close = help_close, .tick = help_tick },
};
const int home_app_count = sizeof home_apps / sizeof home_apps[0];

#define SCENE(number, id, name, about, symbol, color) \
    { id, name, about, symbol, color, .action = "next demo", .open = scene_open, .close = scene_close, .tick = scene_tick, .fast = true, .key = scene_key, .arg = number }
const app_t lab_apps[] = {
    SCENE(0,  "boot",       "Boot",          "Reset and features",        LV_SYMBOL_POWER,     0x0040C0),
    SCENE(1,  "profiles",   "Profiles",      "Six of the video modes",     LV_SYMBOL_VIDEO,     0x0040C0),
    SCENE(2,  "dither",     "Dithering",     "None, 2x2, 4x4",             LV_SYMBOL_IMAGE,     0x008000),
    SCENE(3,  "blend",      "Blend modes",   "XOR, OR, AND",              LV_SYMBOL_COPY,      0x008000),
    SCENE(4,  "primitives", "Primitives",    "16 shapes and lines",        LV_SYMBOL_EDIT,      0xE06000),
    SCENE(5,  "curves",     "Curves",        "Bezier and gradients",       LV_SYMBOL_LOOP,      0xE06000),
    SCENE(6,  "sprites",    "Sprites",       "Turned and mirrored",       LV_SYMBOL_GPS,       0x8040C0),
    SCENE(7,  "panels",     "Panels",        "9-patch and capture",        LV_SYMBOL_STOP,      0x8040C0),
    SCENE(8,  "text",       "Text",          "Sizes, colors, clipping",    LV_SYMBOL_KEYBOARD,  0x008080),
    SCENE(9,  "clipping",   "Clipping",      "Nested rectangles",         LV_SYMBOL_CUT,       0x008080),
    SCENE(10, "chroma",     "Transparency",  "With a key color",           LV_SYMBOL_EYE_CLOSE, 0x008080),
    SCENE(11, "regions",    "Regions",       "Copy, scroll, replace",      LV_SYMBOL_PASTE,     0x008080),
    SCENE(12, "tiles",      "Tiles",         "A scrolling map",            LV_SYMBOL_LIST,      0x20A000),
    SCENE(13, "vram",       "Named memory",  "Find, share, free",          LV_SYMBOL_SD_CARD,   0x606080),
    SCENE(14, "lists",      "Display lists", "Record and play back",       LV_SYMBOL_SAVE,      0x606080),
    SCENE(15, "errors",     "Errors",        "Made on purpose",            LV_SYMBOL_WARNING,   0xC02000),
    SCENE(16, "sync",       "Display sync",  "In time with the beam",     LV_SYMBOL_REFRESH,   0xE02080),
    SCENE(17, "script",     "Script",        "The GPU on its own",        LV_SYMBOL_FILE,      0xE02080),
};
const int lab_app_count = sizeof lab_apps / sizeof lab_apps[0];

const app_t display_app = {
    "display", "Display", "Screen profile", LV_SYMBOL_VIDEO, 0x0080C0,
    .open = display_app_open, .close = display_app_close, .tick = display_app_tick, .key = display_app_key,
};

static const app_t *current;
static bool from_lab;      /* where "back" goes */
static bool from_settings;
static bool changed = true;

static bool in_lab(const app_t *app) { return app >= lab_apps && app < lab_apps + lab_app_count; }

const app_t *app_current(void) { return current; }
void app_changed(void) { changed = true; }

const app_t *app_find(const char *id) {
    for (int i = 0; i < home_app_count; i++) if (strcmp(home_apps[i].id, id) == 0) return &home_apps[i];
    for (int i = 0; i < lab_app_count; i++) if (strcmp(lab_apps[i].id, id) == 0) return &lab_apps[i];
    if (strcmp(display_app.id, id) == 0) return &display_app;
    return NULL;
}

static void leave(void) {
    const app_t *old = current;
    current = NULL;
    if (old && old->close) old->close();
}

void app_open(const app_t *app) {
    if (app == current && app->open != scene_open) return;
    if (settings_profile_confirming() && app != &display_app) settings_revert_profile();
    /* One demo of the lab follows the other without LVGL in between */
    const bool stay = current && current->open == scene_open && app->open == scene_open;
    const bool slideshow = app->arg == SLIDESHOW;
    const bool was_settings = current && strcmp(current->id, "settings") == 0;
    if (slideshow) app = &lab_apps[0];
    if (!stay || slideshow) lab_set_auto(slideshow);
    if (!stay) {
        leave();
        from_lab = !slideshow && in_lab(app);
        from_settings = (app == &display_app && was_settings);
    }
    current = app;
    app->open(app);
    printf("[app] %s\r\n", app->id);
    changed = true;
}

void app_reopen(void) {
    ui_set_rebuild(true);
    if (current) {
        if (current->close) current->close();
        current->open(current);
    } else {
        home_open(NULL);
    }
    ui_set_rebuild(false);
}

static void go_home(const app_t *selected) {
    leave();
    from_lab = from_settings = false;
    home_open(selected);
    printf("[app] home\r\n");
    changed = true;
}

void app_key(app_key_t key) {
    const app_t *const app = current;
    changed = true;
    if (settings_profile_confirming()) {
        if (key == KEY_BACK) {
            sfx_play(SFX_BACK);
            settings_revert_profile();
            return;
        }
        if (key == KEY_HOME) {
            settings_revert_profile();
            sfx_play(SFX_BACK);
            go_home(app_find("settings"));
            return;
        }
    }
    if (key == KEY_HOME || (key == KEY_BACK && app)) {
        if (!app) return;
        sfx_play(SFX_BACK);
        if (key == KEY_BACK && from_lab) {
            leave();
            lab_select(app);
            current = app_find("lab");
            from_lab = false;
            lab_open(current);
            printf("[app] lab\r\n");
        } else if (key == KEY_BACK && from_settings) {
            leave();
            current = app_find("settings");
            from_settings = false;
            settings_open(current);
            printf("[app] settings\r\n");
        } else {
            go_home(in_lab(app) ? app_find("lab") : (app == &display_app ? app_find("settings") : app));
        }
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
    } else if (strcmp(word, "profile") == 0) {
        if (strcmp(rest, "keep") == 0) settings_confirm_profile();
        else if (strcmp(rest, "revert") == 0) settings_revert_profile();
        else {
            const uint8_t id = (uint8_t)strtol(rest, NULL, 0);
            if (display_profile_find(id)) {
                if (current != &display_app) app_open(&display_app);
                settings_try_profile(id);
            }
        }
    } else if (strcmp(word, "auto") == 0) {
        lab_set_auto(number != 0);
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
    for (int i = 0; i < home_app_count + lab_app_count; i++) {
        const app_t *a = i < home_app_count ? &home_apps[i] : &lab_apps[i - home_app_count];
        n += snprintf(json + n, sizeof json - (size_t)n, "%s{\"id\":\"%s\",\"name\":\"%s\",\"about\":\"%s\",\"color\":\"#%06x\",\"lab\":%d}",
                      i ? "," : "", a->id, a->name, a->about, (unsigned)a->color, in_lab(a));
    }
    snprintf(json + n, sizeof json - (size_t)n, "]");
    return json;
}

static void publish(void) {
    char json[384];
    const app_t *a = current;
    clock_time_t t;
    snprintf(json, sizeof json, "{\"app\":\"%s\",\"name\":\"%s\",\"action\":\"%s\",\"types\":%d,\"music\":%d,\"volume\":%d,\"dark\":%d,\"dither\":%d,\"profile\":%u,\"confirming\":%d,\"auto\":%d,\"clock\":%d}",
             a ? a->id : "", a ? a->name : "Home", a && a->action ? a->action : "", a && a->type, settings.music, settings.volume,
             settings.dark, settings.dither, (unsigned)settings.profile, settings_profile_confirming(), lab_auto(), clock_now(&t));
    remote_publish(json);
}

void apps_start(void) {
    remote_start(list_as_json());
    home_open(NULL);
}

void app_tick(void) {
    static uint32_t slow;
    settings_background();
    if (current && current->tick && !current->fast) current->tick();
    if (!current) home_tick();
    if (++slow % 10 == 0) ui_tick();
    static bool knows_time;
    clock_time_t t;
    if (!knows_time && clock_now(&t)) knows_time = changed = true; // the web page sends its own time otherwise
    if (changed) { changed = false; publish(); }
}
