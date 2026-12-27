#include "apps.h"
#include "display_profiles.h"
#include "platform.h"
#include "remote.h"
#include "settings.h"
#include "ui.h"

enum { DISPLAY, BOARD, SPI, SPEED, DRAWING, LINK, VIDEO, MEMORY, LVGL_MEMORY, NETWORK, ADDRESS, UPTIME, ROWS };
static const char *const names[ROWS] = { "Display", "Processors", "Connection", "Pictures", "Drawing by the GPU", "Lost and repeated",
                                         "Shown on the monitor", "Free memory", "Free for LVGL", "Wi-Fi", "Web remote", "Running for" };
static lv_obj_t *value[ROWS];
static uint32_t last_look;
static platform_gpu_stats_t before;

void system_open(const app_t *app) {
    lv_obj_t *part = ui_screen(app);
    int cw = PART_W - 24;
    if (cw > 620) cw = 620;
    const int pad = PART_H < 240 ? 6 : 12;
    const int row_h = PART_H < 300 ? 24 : 31;
    const int font = PART_W < 400 ? 12 : 14;
    const int val_x = cw < 420 ? cw * 42 / 100 : 210;
    lv_obj_t *card = ui_card(part, (PART_W - cw) / 2, pad, cw, PART_H - 2 * pad);
    lv_obj_add_flag(card, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scroll_dir(card, LV_DIR_VER);
    for (int i = 0; i < ROWS; i++) {
        lv_obj_set_pos(ui_muted(card, font, names[i]), 18, 12 + i * row_h);
        value[i] = ui_text(card, font, "");
        lv_obj_set_pos(value[i], val_x, 12 + i * row_h);
    }
    platform_gpu_stats(&before);
    last_look = time_ms() - 1000;
    system_tick();
    ui_show(part, true);
}

void system_close(void) {}

void system_tick(void) {
    const uint32_t ms = time_ms() - last_look;
    if (ms < 1000) return;
    last_look = time_ms();
    platform_gpu_stats_t g;
    platform_gpu_stats(&g);
    remote_info_t r;
    remote_info(&r);
    lv_mem_monitor_t m;
    lv_mem_monitor(&m);
    const display_profile_t *p = display_profile_find(settings.profile);
    const uint32_t tasks = g.tasks - before.tasks, slow = g.slow_tasks - before.slow_tasks, s = time_ms() / 1000;

    char text[ROWS][64];
    if (p) lv_snprintf(text[DISPLAY], 64, "%ux%u, %u bpp (%ux%u@%u)", (unsigned)p->w, (unsigned)p->h, (unsigned)p->bits, (unsigned)p->sig_w, (unsigned)p->sig_h, (unsigned)p->hz);
    else lv_snprintf(text[DISPLAY], 64, "%dx%d", SCREEN_W, SCREEN_H);
    lv_snprintf(text[BOARD], 64, "ESP32-S3, and an RP2350 for graphics");
    lv_snprintf(text[SPI], 64, "SPI at %d.%d MHz", (int)g.spi_mhz, (int)(g.spi_mhz * 10) % 10);
    lv_snprintf(text[SPEED], 64, "%u per second", (unsigned)((g.refreshes - before.refreshes) * 1000 / ms));
    lv_snprintf(text[DRAWING], 64, "%u %%", (unsigned)(tasks ? (tasks - slow) * 100 / tasks : 100));
    lv_snprintf(text[LINK], 64, "%u transfers, %u GPU restarts", (unsigned)g.lost_transfers, (unsigned)g.restarts);
    lv_snprintf(text[VIDEO], 64, "%u pictures", (unsigned)platform_video_frames());
    lv_snprintf(text[MEMORY], 64, "%u KB", (unsigned)(platform_free_heap() / 1024));
    lv_snprintf(text[LVGL_MEMORY], 64, "%u KB", (unsigned)(m.free_size / 1024));
    if (r.state == REMOTE_ONLINE) lv_snprintf(text[NETWORK], 64, "%s, %d dBm", r.network, r.signal);
    else lv_snprintf(text[NETWORK], 64, r.state == REMOTE_OFF ? "Not set up" : "Connecting to %s", r.network);
    if (r.state == REMOTE_ONLINE) lv_snprintf(text[ADDRESS], 64, "http://%s, %d connected", r.ip, r.visitors);
    else lv_snprintf(text[ADDRESS], 64, "Not available");
    lv_snprintf(text[UPTIME], 64, "%u:%02u:%02u", (unsigned)(s / 3600), (unsigned)(s / 60 % 60), (unsigned)(s % 60));
    for (int i = 0; i < ROWS; i++) ui_set_text(value[i], text[i]);
    before = g;
}
