/* platform.h for this PC, and a tour through the demo: every tab, every graphic
 * demo, the game, the serial port. Time only passes when the demo asks for it, so
 * both renderers get exactly the same input. */
#include "platform.h"
#include "shared_state.h"
#include "lv_port_disp.h"
#include "lv_port_indev.h"
#include "host.h"

#include <stdio.h>
#include <string.h>

static uint64_t now_us;
static bool down;
static const char *typed = "";

uint32_t time_us_32(void) { return (uint32_t)now_us; }
void sleep_ms(uint32_t ms) { while (ms--) { now_us += 1000; lv_port_indev_sample(); } }
int getchar_timeout_us(uint32_t timeout_us) { (void)timeout_us; return *typed ? *typed++ : PICO_ERROR_TIMEOUT; }
void platform_led(bool on) { (void)on; }
bool platform_button_down(void) { return down; }
void platform_both(void (*work)(int part)) { work(0); work(1); }
uint32_t platform_video_frames(void) { return (uint32_t)(now_us * 60 / 1000000); }
uint32_t platform_video_restarts(void) { return 0; }
void lv_port_disp_init(void) { host_display(); }

/* The sound is computed, since it shares the random numbers with the demos, but
 * nobody hears it */
static void (*fill)(void);
static uint64_t played;
void platform_audio_start(void (*f)(void)) { fill = f; }
int platform_audio_wanted(void) { return (int)(now_us * 48 / 1000 - played); }
void platform_audio_write(const int16_t *samples, int count) { (void)samples; played += (uint64_t)count; }

static void run(int ms) { for (const uint64_t end = now_us + (uint64_t)ms * 1000; now_us < end;) { demo_loop(); fill(); } }
static void show(const char *what) { host_record(); printf("PICTURE %s\n", what); }
static void press(int ms) { down = true; run(ms); down = false; run(30); }
static void click(void) { press(60); run(400); }
static void twice(void) { press(60); press(60); run(400); }
static void next_tab(const char *name) {
    char text[64];
    down = true; run(850);
    /* the tabs slide */
    for (int i = 0; i < 4; i++) { run(50); snprintf(text, sizeof text, "%s-slide%d", name, i); show(text); }
    down = false; run(600);
    show(name);
}

int main(int argc, char **argv) {
    host_open(argc, argv);
    demo_setup();
    run(500);           show("dashboard");
    click(); run(2500); show("dashboard-running");
    twice(); click();   show("dashboard-mode");
    typed = "{\"time\": \"07:08:09\", \"date\": \"2027-01-02\"}\n";
    run(300);           show("dashboard-toast");
    run(3000);          show("dashboard-synced");

    next_tab("controls");
    click();            show("controls-light");
    twice(); click();   show("controls-audio");
    twice();            show("controls-slider");
    twice(); click();   show("controls-dark");
    click();            show("controls-light-again");

    next_tab("editor");
    typed = "Hello from the serial port!\rA second line\x1b[D\x1b[D\x1b[D\x1b[Dnew \b";
    run(900);           show("editor-text");

    next_tab("demo");
    static const char *const names[4] = { "water", "pipes", "landscape", "raytracer" };
    for (int i = 0; i < 4; i++) {
        for (int k = 0; k < i; k++) twice();
        click(); click();
        char text[40];
        for (int k = 0; k < 3; k++) { run(400); snprintf(text, sizeof text, "%s-%d", names[i], k); show(text); }
        twice();
        snprintf(text, sizeof text, "menu-after-%s", names[i]);
        show(text);
    }

    next_tab("system");
    next_tab("game");
    click();
    for (int i = 0; i < 6; i++) { char text[40]; press(40); run(350); snprintf(text, sizeof text, "game-%d", i); show(text); }
    run(3000);          show("game-over");
    next_tab("dashboard-again");
    host_finish();
    return 0;
}
