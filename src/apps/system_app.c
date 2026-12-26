#include "apps.h"
#include "platform.h"
#include "remote.h"
#include "ui.h"

enum { BOARD, SPI, SPEED, DRAWING, LINK, VIDEO, MEMORY, LVGL_MEMORY, NETWORK, ADDRESS, UPTIME, ROWS };
static const char *const names[ROWS] = { "Processors", "Connection", "Pictures", "Drawing by the GPU", "Lost and repeated", "Shown on the monitor",
                                         "Free memory", "Free for LVGL", "Wi-Fi", "Web remote", "Running for" };
static lv_obj_t *value[ROWS];
static uint32_t last_look;
static platform_gpu_stats_t before;

void system_open(const app_t *app) {
    lv_obj_t *part = ui_screen(app), *card = ui_card(part, 60, 12, 520, PART_H - 24);
    for (int i = 0; i < ROWS; i++) {
        lv_obj_set_pos(ui_muted(card, 14, names[i]), 24, 16 + i * 34);
        value[i] = ui_text(card, 14, "");
        lv_obj_set_pos(value[i], 210, 16 + i * 34);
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
    const uint32_t tasks = g.tasks - before.tasks, slow = g.slow_tasks - before.slow_tasks, s = time_ms() / 1000;

    char text[ROWS][64];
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
