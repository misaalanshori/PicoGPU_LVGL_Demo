/* platform.h and remote.h for this PC, and a tour through all apps: with the button,
 * with the remote, and with the serial port. Time only passes when the program asks
 * for it, so both renderers get exactly the same input. */
#include "app.h"
#include "display_profiles.h"
#include "platform.h"
#include "remote.h"
#include "settings.h"
#include "ui.h"
#include "gpu.h"
#include "gpu_driver.h"
#include "host.h"
#include "lv_picogpu.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint64_t now_us;
static bool down;
static const char *typed = "";

static void advance(uint32_t us) {
    const uint64_t before = now_us / 1000;
    now_us += us;
    if (now_us / 1000 != before) button_sample();
}
uint32_t time_us_32(void) { advance(10); return (uint32_t)now_us; } /* only the demos ask, and some wait */
uint32_t time_ms(void) { return (uint32_t)(now_us / 1000); }
void sleep_ms(uint32_t ms) { while (ms--) advance(1000); }
int getchar_timeout_us(uint32_t timeout_us) { (void)timeout_us; return *typed ? *typed++ : PICO_ERROR_TIMEOUT; }
void platform_led(bool on) { (void)on; }
bool platform_button_down(void) { return down; }
void platform_both(void (*work)(int part)) { work(0); work(1); }
uint32_t platform_free_heap(void) { return 200 * 1024; }

static struct { char key[16]; int value; } saved[8];
int platform_load(const char *key, int otherwise) {
    for (int i = 0; i < 8; i++) if (strcmp(saved[i].key, key) == 0) return saved[i].value;
    return otherwise;
}
void platform_save(const char *key, int value) {
    for (int i = 0; i < 8; i++) if (!saved[i].key[0] || strcmp(saved[i].key, key) == 0) { strcpy(saved[i].key, key); saved[i].value = value; return; }
    printf("too many settings\n"); exit(1);
}

/* The demos of the lab always use the PC's GPU, also when LVGL draws by itself */
static int cur_w = 848, cur_h = 480;
int platform_screen_w(void) { return cur_w; }
int platform_screen_h(void) { return cur_h; }
bool platform_display(void) {
    const display_profile_t *p = display_profile_find(settings.profile);
    if (!p) p = display_profile_find(DISPLAY_DEFAULT_PROFILE);
    cur_w = p->w;
    cur_h = p->h;
    host_display();
    return true;
}
bool platform_set_profile(uint8_t profile_id) {
    const display_profile_t *p = display_profile_find(profile_id);
    if (!p) return false;
    uint8_t fmt = 0;
    uint16_t count = 0;
    const uint16_t *pal = display_palette_for(p->bits, settings.dark, &fmt, &count);
    const lv_picogpu_config_t config = {
        .profile = p->id, .hor_res = p->w, .ver_res = p->h,
        .reserve = p->has_sound ? SOUND_BUFFER : 0, .dither = settings.dither,
        .pixel_format = fmt, .palette = pal, .palette_size = count,
    };
    if (!host_reconfigure(&config)) return false;
    cur_w = p->w;
    cur_h = p->h;
    return true;
}
void platform_update_palette(bool dark) {
    const display_profile_t *p = display_profile_find(settings.profile);
    if (!p || !host_gpu) return;
    uint8_t fmt = 0;
    uint16_t count = 0;
    const uint16_t *pal = display_palette_for(p->bits, dark, &fmt, &count);
    if (pal) lv_picogpu_set_palette(pal, count);
}
uint32_t platform_video_frames(void) { return (uint32_t)(now_us * 60 / 1000000); }
uint32_t platform_video_time_us(void) { return (uint32_t)(now_us - now_us % 16667); }
void platform_set_dither(bool on) { (void)on; }
void platform_gpu_stats(platform_gpu_stats_t *s) { *s = (platform_gpu_stats_t){ .refreshes = platform_video_frames(), .tasks = 100, .spi_mhz = 40 }; }
static bool taken;
void platform_gpu_take(void) { taken = test_gpu_borrowed = true; if (host_gpu) lv_picogpu_suspend(); }
void platform_gpu_give_back(void) { taken = test_gpu_borrowed = false; if (host_gpu && !lv_picogpu_resume()) { printf("resume failed\n"); exit(1); } }
void platform_gpu_lock(void) {}
void platform_gpu_unlock(void) {}
void platform_gpu_profile(uint8_t profile, bool reserve_vm) {
    if (!taken) { printf("SYSTEM_CONFIG while LVGL has the GPU\n"); exit(1); }
    gpu_system_config(profile, reserve_vm);
}
bool platform_gpu_reset(void) { gpu_soft_reset(); return true; }

/* The sound is computed, but nobody hears it */
static void (*fill)(void);
static uint64_t played;
void platform_audio_start(void (*f)(void)) { fill = f; }
int platform_audio_wanted(void) { return (int)(now_us * 48 / 1000 - played); }
void platform_audio_write(const int16_t *samples, int count) { (void)samples; played += (uint64_t)count; }

/* The remote */
static const char *command;
static remote_info_t info = { .state = REMOTE_CONNECTING, .network = "HomeNet", .name = "picogpu.local" };
static char state[400];
void remote_start(const char *apps_json) { if (strlen(apps_json) > 4000) { printf("the list of apps is too long\n"); exit(1); } }
void remote_info(remote_info_t *i) { *i = info; }
void remote_publish(const char *json) { strcpy(state, json); }
bool remote_poll(char *line, size_t size) {
    if (!command) return false;
    snprintf(line, size, "%s", command);
    command = NULL;
    return true;
}

static void run(int ms) { for (const uint64_t end = now_us + (uint64_t)ms * 1000; now_us < end;) { demo_loop(); fill(); } }
static void show(const char *what) { host_record(); printf("PICTURE %s\n", what); }
static void press(int ms) { down = true; run(ms); down = false; run(30); }
static void click(void) { press(60); }
static void tell(const char *line) { command = line; run(40); }
static void expect(const char *app) {
    const char *is = app_current() ? app_current()->id : "home";
    if (strcmp(is, app) != 0) { printf("%s is open instead of %s\n", is, app); exit(1); }
}
static void visit(const char *app) {
    char line[40];
    snprintf(line, sizeof line, "app %s", app);
    tell(line);
    run(400);
    expect(app);
}

int main(int argc, char **argv) {
    host_open(argc, argv);
    demo_setup();
    run(500);                         show("home-connecting");
    info.state = REMOTE_ONLINE; info.signal = -50; strcpy(info.ip, "192.168.123.45");
    typed = "{\"time\": \"20:51:49\", \"date\": \"2026-12-26\"}\n";
    run(600);                         show("home-toast");
    run(3000);                        show("home");

    /* Everything with the button: open, select, press, go home */
    click(); run(200);                show("home-second");
    for (int i = 1; i < home_app_count; i++) click();
    down = true; run(300);            show("home-holding");
    run(300); down = false; run(500); expect("clock"); show("clock");
    press(700); run(1500);            show("clock-running");
    down = true; run(900);            show("clock-holding");
    run(600); down = false; run(400); expect("home"); show("home-after-clock");

    visit("notes");                   show("notes");
    typed = "Hello from the serial port!\rA second line\x1b[D\x1b[D\x1b[D\x1b[Dnew \b";
    run(900);                         show("notes-typed");
    tell("text  and the remote\\n");  show("notes-remote");
    press(700); run(400); expect("home");

    visit("settings");                show("settings");
    tell("key down"); tell("key right"); tell("volume 30"); show("settings-changed");
    if (!strstr(state, "\"music\":1,\"volume\":30,")) { printf("wrong state: %s\n", state); exit(1); }

    /* Display settings page: navigate via Settings -> Display, test all 32 profiles,
     * 15s auto-revert, Back revert, and explicit Keep confirmation. */
    tell("key down"); tell("key down"); tell("key down"); tell("key ok"); run(400);
    expect("display");                show("display");

    /* Try switching to 640x360 and wait 16s without confirming -> must auto-revert to 848x480 */
    tell("profile 0x04"); run(200);
    if (settings.profile != GPU_PROFILE_640x360_SINGLE || !settings_profile_confirming()) {
        printf("profile preview did not start\n"); exit(1);
    }
    if (platform_load("profile", 0) != 0) { printf("unconfirmed profile was saved to flash\n"); exit(1); }
    run(15200);
    if (settings.profile != DISPLAY_DEFAULT_PROFILE || settings_profile_confirming()) {
        printf("profile did not auto-revert after 15s (profile=0x%02X)\n", settings.profile); exit(1);
    }
    show("display-reverted");

    /* Try switching and pressing Back -> immediate revert */
    tell("profile 0x02"); run(200);
    if (settings.profile != GPU_PROFILE_640x480_SINGLE || !settings_profile_confirming()) {
        printf("profile 0x02 preview failed\n"); exit(1);
    }
    tell("key back"); run(200);
    if (settings.profile != DISPLAY_DEFAULT_PROFILE || settings_profile_confirming()) {
        printf("Back did not revert profile\n"); exit(1);
    }

    /* Try switching and pressing Keep -> persists to flash */
    tell("profile 0x04"); run(200);
    tell("key right"); tell("key ok"); run(200);
    if (settings.profile != GPU_PROFILE_640x360_SINGLE || settings_profile_confirming()) {
        printf("Keep did not confirm profile\n"); exit(1);
    }
    if (platform_load("profile", 0) != GPU_PROFILE_640x360_SINGLE) {
        printf("confirmed profile was not saved\n"); exit(1);
    }

    /* Switch through EVERY SINGLE ONE of the 32 profiles and render a frame to prove all work */
    for (int i = 0; i < display_profile_count; i++) {
        char cmd[32];
        snprintf(cmd, sizeof cmd, "profile 0x%02X", (unsigned)display_profiles[i].id);
        tell(cmd);
        run(80);
        if (settings.profile != display_profiles[i].id) {
            printf("profile 0x%02X (%s) failed!\n", (unsigned)display_profiles[i].id, display_profiles[i].label);
            exit(1);
        }
    }
    /* Return to default 848x480 and confirm */
    tell("profile 0x06"); run(100);
    tell("profile keep"); run(200);
    if (settings.profile != DISPLAY_DEFAULT_PROFILE || cur_w != 848 || cur_h != 480) {
        printf("failed to return to default profile\n"); exit(1);
    }
    tell("key back"); run(400); expect("settings");

    tell("dark 0"); run(100);         show("settings-light");
    visit("system");                  show("system-light");
    visit("clock");                   show("clock-light");
    visit("lab");                     show("lab-light");
    tell("key home"); run(400);       show("home-light");
    tell("dark 1");
    visit("system");                  show("system");
    visit("help");                    show("help");

    static const char *const visuals[4] = { "water", "pipes", "landscape", "raytracer" };
    for (int i = 0; i < 4; i++) {
        visit(visuals[i]); click();
        char text[40];
        for (int k = 0; k < 2; k++) { run(500); snprintf(text, sizeof text, "%s-%d", visuals[i], k); show(text); }
    }
    press(600); run(400); expect("home"); show("home-after-raytracer");

    visit("flappy");                  show("flappy");
    for (int i = 0; i < 9; i++) { char text[40]; press(40); run(340); snprintf(text, sizeof text, "flappy-%d", i); show(text); }
    run(3000);                        show("flappy-over");

    /* All resolutions, and other colors */
    visit("screens");
    for (int i = 0; i < 28; i++) { run(i % 4 * 200); tell("key right"); }
    for (int i = 0; i < 5; i++) { run(50); tell(i % 2 ? "key left" : "key down"); }
    tell("key back"); run(400); expect("home"); show("home-after-screens");
    if (test_gpu_stats.foreign < 28) { printf("not all resolutions were shown\n"); exit(1); }

    /* The lab: all demos, forwards with the button, then back */
    visit("lab");                     show("lab");
    press(700); run(300); expect("boot");
    for (int i = 1; i <= lab_app_count; i++) { run(300); click(); run(150); expect(lab_apps[i % lab_app_count].id); }
    tell("key left"); expect("script");
    press(700); run(400); expect("lab"); show("lab-after-script");
    tell("app slideshow"); run(300); expect("boot");
    if (!strstr(state, "\"auto\":1")) { printf("no slideshow: %s\n", state); exit(1); }
    run(4500); expect("profiles");
    tell("key back"); run(400); expect("home"); show("home-after-slideshow");
    if (test_gpu_stats.foreign < 36) { printf("the demos did not run\n"); exit(1); }

    lv_mem_monitor_t m;
    lv_mem_monitor(&m);
    printf("LVGL's memory: at most %u KB of %u used\n", (unsigned)(m.max_used / 1024), (unsigned)(m.total_size / 1024));
    host_finish();
    return 0;
}
