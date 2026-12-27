// The ESP32-S3 side of platform.h, and the Arduino entry points.
#include "platform.h"
#include "app.h"
#include "display_profiles.h"
#include "settings.h"

#include <Arduino.h>
#include <Preferences.h>
#include <stdio.h>

#include "lv_picogpu_esp32.h"

#define BUTTON_PIN 0   // BOOT: an ordinary button once the board is running
#define RGB_LED_PIN 48 // WS2812

// LVGL and the apps use more than Arduino's 8 KB
SET_LOOP_TASK_STACK_SIZE(16 * 1024);

uint32_t time_us_32(void) { return micros(); }
uint32_t time_ms(void) { return (uint32_t)(esp_timer_get_time() / 1000); }
void sleep_ms(uint32_t ms) { delay(ms); }
uint32_t platform_free_heap(void) { return heap_caps_get_free_size(MALLOC_CAP_INTERNAL); }

#ifdef BOARD_TEST
// test/board.py presses and releases the button with the characters 1 and 2. Like the
// button they must not wait for the main loop.
static volatile bool s_remote_down;
static QueueHandle_t s_typed;

static void remote_task(void *) {
    for (;; vTaskDelay(1)) {
        while (Serial.available()) {
            const char c = (char)Serial.read();
            if (c == 1 || c == 2) s_remote_down = c == 1;
            else xQueueSend(s_typed, &c, 0);
        }
    }
}

int getchar_timeout_us(uint32_t timeout_us) {
    (void)timeout_us;
    char c;
    return xQueueReceive(s_typed, &c, 0) ? c : PICO_ERROR_TIMEOUT;
}
#else
static const bool s_remote_down = false;

int getchar_timeout_us(uint32_t timeout_us) {
    (void)timeout_us;
    return Serial.available() ? Serial.read() : PICO_ERROR_TIMEOUT;
}
#endif

void platform_led(bool on) {
    const uint8_t level = on ? 12 : 0;
    neopixelWrite(RGB_LED_PIN, level, level, level);
}

bool platform_button_down(void) { return digitalRead(BUTTON_PIN) == LOW || s_remote_down; }

// ---------------------------------------------------------------------------
// The other core
// ---------------------------------------------------------------------------
static TaskHandle_t s_helper, s_main;
static void (*volatile s_work)(int);

static void helper_task(void *) {
    for (;;) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        s_work(1);
        xTaskNotifyGive(s_main);
    }
}

void platform_both(void (*work)(int part)) {
    s_work = work;
    s_main = xTaskGetCurrentTaskHandle();
    xTaskNotifyGive(s_helper);
    work(0);
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
}

// ---------------------------------------------------------------------------
// Settings. Writing to the flash stops everything that runs from it for a moment, so
// this waits until nothing has changed for a second.
// ---------------------------------------------------------------------------
static Preferences s_flash;
static struct { const char *key; int value; bool waiting; } s_changed[8];
static uint32_t s_changed_at;

int platform_load(const char *key, int otherwise) { return s_flash.getInt(key, otherwise); }

void platform_save(const char *key, int value) {
    for (auto &c : s_changed) {
        if (c.key && strcmp(c.key, key) != 0) continue;
        c = { key, value, true };
        s_changed_at = millis();
        return;
    }
}

static void save_settings(void) {
    if (millis() - s_changed_at < 1000) return;
    for (auto &c : s_changed) {
        if (c.waiting && s_flash.getInt(c.key, c.value + 1) != c.value) s_flash.putInt(c.key, c.value);
        c.waiting = false;
    }
}

// ---------------------------------------------------------------------------
// The GPU
// ---------------------------------------------------------------------------
static const lv_picogpu_port_t *s_port;
static bool s_borrowed; // LVGL does not use the GPU at the moment
static int s_screen_w = 848, s_screen_h = 480;
static bool s_has_sound = true;

int platform_screen_w(void) { return s_screen_w; }
int platform_screen_h(void) { return s_screen_h; }

static lv_picogpu_config_t make_display_config(const display_profile_t *p) {
    uint8_t fmt = 0;
    uint16_t count = 0;
    const uint16_t *pal = display_palette_for(p->bits, settings.dark, &fmt, &count);
    lv_picogpu_config_t config = {};
    config.profile = p->id;
    config.hor_res = p->w;
    config.ver_res = p->h;
    config.surface_size = 0;
    config.reserve = p->has_sound ? SOUND_BUFFER : 0;
    config.dither = settings.dither;
    config.allow_tearing = false;
    config.pixel_format = fmt;
    config.palette = pal;
    config.palette_size = count;
    return config;
}

bool platform_display(void) {
    const lv_picogpu_esp32_config_t wiring = LV_PICOGPU_ESP32_CONFIG_DEFAULT();
    const display_profile_t *p = display_profile_find(settings.profile);
    if (!p) p = display_profile_find(DISPLAY_DEFAULT_PROFILE);
    const lv_picogpu_config_t config = make_display_config(p);
    s_port = lv_picogpu_esp32_init(&wiring);
    if (!s_port || !lv_picogpu_create(s_port, &config)) {
        printf("[main] ERROR: no PicoGPU found!\r\n");
        return false;
    }
    s_screen_w = p->w;
    s_screen_h = p->h;
    s_has_sound = p->has_sound;
    printf("[main] PicoGPU ready, SPI at %.1f MHz, profile 0x%02X (%dx%d %dbpp)\r\n",
           lv_picogpu_esp32_clock() / 1e6, (unsigned)p->id, p->w, p->h, (int)p->bits);
    return true;
}

static void start_sound(void);
static uint32_t s_capacity;

bool platform_set_profile(uint8_t profile_id) {
    const display_profile_t *p = display_profile_find(profile_id);
    if (!p) return false;
    const lv_picogpu_config_t config = make_display_config(p);
    if (!lv_picogpu_reconfigure(&config)) return false;
    s_screen_w = p->w;
    s_screen_h = p->h;
    s_has_sound = p->has_sound;
    lv_picogpu_lock();
    if (s_has_sound) start_sound();
    else s_capacity = 0;
    lv_picogpu_unlock();
    printf("[display] switched to profile 0x%02X (%s)\r\n", (unsigned)p->id, p->label);
    return true;
}

void platform_update_palette(bool dark) {
    const display_profile_t *p = display_profile_find(settings.profile);
    if (!p) return;
    uint8_t fmt = 0;
    uint16_t count = 0;
    const uint16_t *pal = display_palette_for(p->bits, dark, &fmt, &count);
    if (pal) lv_picogpu_set_palette(pal, count);
}

uint32_t platform_video_frames(void) { return lv_picogpu_esp32_frame_count(); }
uint32_t platform_video_time_us(void) { return (uint32_t)lv_picogpu_esp32_frame_time(); }
void platform_set_dither(bool on) { lv_picogpu_set_dither(on); }
void platform_gpu_lock(void) { lv_picogpu_lock(); }
void platform_gpu_unlock(void) { lv_picogpu_unlock(); }

void platform_gpu_stats(platform_gpu_stats_t *stats) {
    const lv_picogpu_stats_t *s = lv_picogpu_get_stats();
    *stats = { s->refreshes, s->tasks, s->slow_tasks, s->lost_transfers, s->restarts, lv_picogpu_esp32_clock() / 1e6f };
}

// ---------------------------------------------------------------------------
// Sound
// ---------------------------------------------------------------------------
// How many samples the GPU still has follows from the time, so asking it is only the
// occasional check: its answer waits for all drawing that has been sent before. The
// estimate must never be too low, because samples that do not fit are lost.
#define RATE 48000
#define CLOCK_ERROR 16 // samples per second that the two crystals may differ, and more

static void (*s_fill)(void);
static uint32_t s_queued;             // samples in the GPU's buffer: at most, at s_since
static int64_t s_since;               // microseconds
static uint32_t s_underruns;
static uint32_t s_least = UINT32_MAX; // that were left when the GPU was asked

// All of this with the lock held
static void ask_gpu(void) {
    uint16_t queued = 0, capacity = 0;
    gpu_audio_get_state(&queued, &capacity, &s_underruns);
    s_since = esp_timer_get_time(); // later than the answer
    if (capacity && queued < s_least) s_least = queued;
    s_queued = queued + CLOCK_ERROR;
    s_capacity = capacity;
}

static void start_sound(void) {
    // The samples are at the end of VRAM. LVGL has it reserved, and the demos fill VRAM
    // from the start and never get that far. Next to a script heap there is no memory
    // for the packets, so it stays silent there.
    const uint32_t place = s_borrowed ? (gpu_get_vram_used() + gpu_get_vram_free() - SOUND_BUFFER) & ~3u : lv_picogpu_reserved();
    gpu_audio_config_in_vram(RATE, 1, place, SOUND_BUFFER);
    ask_gpu();
}

int platform_audio_wanted(void) {
    lv_picogpu_lock();
    const int64_t now = esp_timer_get_time();
    uint32_t played = (uint32_t)((now - s_since) * RATE / 1000000);
    if (played >= s_queued) { // empty, and the next samples take a moment to arrive
        s_since = now;
        s_queued = 2 * CLOCK_ERROR + RATE / 500;
        played = 0;
    }
    const uint32_t left = s_queued - played;
    const int wanted = s_capacity > left ? (int)(s_capacity - left) : 0;
    lv_picogpu_unlock();
    return wanted;
}

void platform_audio_write(const int16_t *samples, int count) {
    lv_picogpu_lock();
    if (s_capacity) { // it may have been switched off meanwhile
        gpu_audio_write(samples, (uint32_t)count);
        gpu_batch_flush();
        s_queued += (uint32_t)count;
    }
    lv_picogpu_unlock();
}

static void audio_task(void *) {
    for (uint32_t i = 0;; i++) {
        if (i % 200 == 0) {
            lv_picogpu_lock();
            ask_gpu();
            if (!s_capacity && !s_borrowed && s_has_sound && gpu_get_profile() != 0xFF) start_sound(); // the start, or the GPU was reset
            lv_picogpu_unlock();
        }
        s_fill();
        vTaskDelay(pdMS_TO_TICKS(5));
    }
}

void platform_audio_start(void (*fill)(void)) {
    s_fill = fill;
    xTaskCreatePinnedToCore(audio_task, "audio", 4096, nullptr, 5, nullptr, 0);
}

// ---------------------------------------------------------------------------
// The GPU without LVGL
// ---------------------------------------------------------------------------
void platform_gpu_take(void) {
    lv_picogpu_lock();
    lv_picogpu_suspend();
    s_borrowed = true;
    gpu_batch_begin(s_port->buffer, s_port->buffer_size, s_port->send);
    lv_picogpu_unlock();
}

void platform_gpu_give_back(void) {
    lv_picogpu_lock();
    s_borrowed = false;
    if (lv_picogpu_resume() && s_has_sound) start_sound();
    else if (!s_has_sound) s_capacity = 0;
    lv_picogpu_unlock();
}

void platform_gpu_profile(uint8_t profile, bool reserve_vm) {
    gpu_system_config(profile, reserve_vm ? GPU_RESERVE_VM_YES : GPU_RESERVE_VM_NO);
    start_sound();
}

bool platform_gpu_reset(void) {
    gpu_batch_flush();
    s_capacity = 0;
    return lv_picogpu_esp32_reset();
}

// ---------------------------------------------------------------------------
// Start
// ---------------------------------------------------------------------------
static int write_serial(void *, const char *text, int len) {
    Serial.write((const uint8_t *)text, (size_t)len);
    return len;
}

void setup() {
    Serial.begin(115200);
    // Text that nobody reads is dropped after this time, once, and then without waiting.
    // Not 0: HWCDC::write() counts down from it and only then compares with 0, so that
    // the program would stand still as soon as the buffer is full.
    Serial.setTxTimeoutMs(20);
    pinMode(BUTTON_PIN, INPUT_PULLUP);
    s_flash.begin("demo");

    // printf() goes to the same port
    FILE *out = funopen(nullptr, nullptr, write_serial, nullptr, nullptr);
    setvbuf(out, nullptr, _IOLBF, 256);
    stdout = out;

    // Arduino's loop() runs on core 1; core 0 has time left
    xTaskCreatePinnedToCore(helper_task, "helper", 8 * 1024, nullptr, 1, &s_helper, 0);
#ifdef BOARD_TEST
    s_typed = xQueueCreate(256, 1);
    xTaskCreatePinnedToCore(remote_task, "remote", 3 * 1024, nullptr, 3, nullptr, 0);
#endif

    demo_setup();

    esp_timer_handle_t button;
    esp_timer_create_args_t every_ms = {};
    every_ms.callback = [](void *) { button_sample(); };
    every_ms.name = "button";
    esp_timer_create(&every_ms, &button);
    esp_timer_start_periodic(button, 1000);
}

#ifdef BOARD_TEST
// Once a second: how fast everything is
static void report(uint32_t loop_us) {
    static uint32_t from, longest, loops, video;
    static lv_picogpu_stats_t old;
    if (loop_us > longest) longest = loop_us;
    loops++;
    if (millis() - from < 1000) return;
    const lv_picogpu_stats_t now = *lv_picogpu_get_stats();
    const uint32_t frames = lv_picogpu_esp32_frame_count(), ms = millis() - from;
    printf("[test] %u ms: video %u, refreshes %u, loops %u, longest %u us, tasks %u slow %u, uploads %u bytes, silences %u, least sound %u, lost %u, restarts %u, heap %u\r\n",
           (unsigned)ms, (unsigned)(frames - video), (unsigned)(now.refreshes - old.refreshes), (unsigned)loops, (unsigned)longest,
           (unsigned)(now.tasks - old.tasks), (unsigned)(now.slow_tasks - old.slow_tasks), (unsigned)(now.upload_bytes - old.upload_bytes),
           (unsigned)s_underruns, (unsigned)s_least, (unsigned)now.lost_transfers, (unsigned)now.restarts, (unsigned)platform_free_heap());
    old = now;
    video = frames;
    from = millis();
    longest = loops = 0;
    s_least = UINT32_MAX;
}

void loop() {
    const uint32_t start = micros();
    demo_loop();
    save_settings();
    report(micros() - start);
}
#else
void loop() {
    demo_loop();
    save_settings();
}
#endif
