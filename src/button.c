/* One button for everything:
 *   click          select the next thing, or the app's action
 *   hold           press what is selected, or go back if there is nothing to press
 *   keep holding   home */
#include "app.h"
#include "platform.h"
#include "ui.h"

#define HOLD_MS 500
#define HOME_MS 1300

/*---------------------------------------------------------------------------
 * Every millisecond, however long the main loop takes for a picture
 *--------------------------------------------------------------------------*/
#define MAX_CHANGES 16
static struct { uint32_t time_ms; bool pressed; } changes[MAX_CHANGES];
static uint32_t changes_in, changes_out;

void button_sample(void) {
    static bool stable;
    static int count; /* samples in a row that differ from `stable` */
    if (platform_button_down() == stable) { count = 0; return; }
    if (++count < 5) return;
    stable = !stable;
    count = 0;
    if (changes_in - __atomic_load_n(&changes_out, __ATOMIC_ACQUIRE) >= MAX_CHANGES) return;
    changes[changes_in % MAX_CHANGES].time_ms = time_ms();
    changes[changes_in % MAX_CHANGES].pressed = stable;
    __atomic_store_n(&changes_in, changes_in + 1, __ATOMIC_RELEASE);
}

/*---------------------------------------------------------------------------
 * What it means
 *--------------------------------------------------------------------------*/
static bool down, done; /* done: this press has had its effect */
static uint32_t since;

static bool can_go_home(void) { return app_current() && !app_current()->action && ui_has_choice(); }

static void held(uint32_t ms) {
    if (done) return;
    const app_t *app = app_current();
    if (ms < HOLD_MS) { if (ms > 150) ui_hold((int)(ms * (can_go_home() ? 40 : 100) / HOLD_MS), NULL); return; }
    if (can_go_home()) {
        if (ms < HOME_MS) { ui_hold(40 + (int)((ms - HOLD_MS) * 60 / (HOME_MS - HOLD_MS)), "Release: select   " LV_SYMBOL_BULLET "   Keep holding: home"); return; }
        app_key(KEY_HOME);
    } else {
        app_key(app ? KEY_BACK : KEY_OK);
    }
    done = true;
    ui_hold(0, NULL);
}

static void changed(bool pressed, uint32_t now) {
    if (pressed) {
        down = true;
        done = false;
        since = now;
        const app_t *app = app_current();
        if (app && app->on_press) app_key(KEY_CLICK);
        return;
    }
    const uint32_t ms = now - since;
    held(ms);
    down = false;
    ui_hold(0, NULL);
    if (done) return;
    const app_t *app = app_current();
    if (ms >= HOLD_MS) app_key(KEY_OK);
    else if (!(app && app->on_press)) app_key(KEY_CLICK);
}

void button_poll(void) {
    uint32_t out = changes_out;
    while (out != __atomic_load_n(&changes_in, __ATOMIC_ACQUIRE)) {
        const bool pressed = changes[out % MAX_CHANGES].pressed;
        const uint32_t when = changes[out % MAX_CHANGES].time_ms;
        __atomic_store_n(&changes_out, ++out, __ATOMIC_RELEASE);
        changed(pressed, when);
    }
    if (down) held(time_ms() - since);
}
