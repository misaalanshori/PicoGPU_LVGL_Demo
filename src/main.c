#include "app.h"
#include "apps/apps.h"
#include "audio.h"
#include "clock.h"
#include "platform.h"
#include "remote.h"
#include "settings.h"
#include "ui.h"

#include <stdio.h>
#include <string.h>

void demo_setup(void) {
    platform_led(true);
    settings_load();
    lv_init();
    lv_tick_set_cb(time_ms);
    if (!platform_display()) return;
    ui_start(settings.dark);
    platform_set_dither(settings.dither);
    audio_start();
    apps_start();
    printf("[main] ready\r\n");
}

/* The serial port: text for an app that wants some, otherwise lines like those of the
 * remote, or {"time": "20:51:49", "date": "2026-07-12"} to set the clock */
static void read_serial(void) {
    static char line[128];
    static size_t used;
    for (int c = getchar_timeout_us(0); c != PICO_ERROR_TIMEOUT; c = getchar_timeout_us(0)) {
        const app_t *app = app_current();
        if (app && app->type) { app->type((char)c); used = 0; continue; }
        if (c != '\n' && c != '\r') { if (used < sizeof line - 1) line[used++] = (char)c; continue; }
        line[used] = 0;
        used = 0;
        if (line[0] != '{') { app_command(line); continue; }
        const char *time = strstr(line, "\"time\""), *date = strstr(line, "\"date\"");
        int h, m, s, y, mo, d;
        const bool ok = time && date && sscanf(time, "\"time\" : \"%d:%d:%d", &h, &m, &s) == 3
                        && sscanf(date, "\"date\" : \"%d-%d-%d", &y, &mo, &d) == 3 && clock_set(y, mo, d, h, m, s);
        ui_toast(ok ? "The clock is set" : "This is not a time");
    }
}

void demo_loop(void) {
    static uint32_t last_tick, last_blink, loops;
    static bool led;

    read_serial();
    char command[256];
    while (remote_poll(command, sizeof command)) app_command(command);

    lv_timer_handler();
    button_poll();

    const uint32_t now = time_ms();
    if (now - last_tick >= 20) {
        last_tick = now;
        app_tick();
    }
    const app_t *app = app_current();
    if (app && app->fast) app->tick();
    clock_app_background();

    if (platform_video_frames() - last_blink >= 30) {
        last_blink = platform_video_frames();
        platform_led(led = !led);
    }
    if (++loops % 5000 == 0) printf("[main] %u loops, %u video frames\r\n", (unsigned)loops, (unsigned)platform_video_frames());

    sleep_ms(1);
}
