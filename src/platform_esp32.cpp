// The ESP32-S3 side of platform.h, and the Arduino entry points.
#include "platform.h"
#include "lv_port_indev.h"

#include <Arduino.h>
#include <stdio.h>

#include "lv_picogpu_esp32.h"

#define BUTTON_PIN 0   // BOOT: an ordinary button once the board is running
#define RGB_LED_PIN 48 // WS2812

// LVGL and the demo's callbacks use more than Arduino's 8 KB
SET_LOOP_TASK_STACK_SIZE(16 * 1024);

uint32_t time_us_32(void) { return micros(); }
void sleep_ms(uint32_t ms) { delay(ms); }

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
uint32_t platform_video_frames(void) { return lv_picogpu_esp32_frame_count(); }
uint32_t platform_video_restarts(void) { return lv_picogpu_get_stats()->restarts; }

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
// Sound
// ---------------------------------------------------------------------------
// How many samples the GPU still has follows from the time, so asking it is only the
// occasional check: its answer waits for all drawing that has been sent before. The
// estimate must never be too low, because samples that do not fit are lost.
#define RATE 48000
#define CLOCK_ERROR 16 // samples per second that the two crystals may differ, and more

static void (*s_fill)(void);
static uint32_t s_capacity, s_queued; // samples in the GPU's buffer: at most, at s_since
static int64_t s_since;               // microseconds
static uint32_t s_underruns;
static uint32_t s_least = UINT32_MAX; // that were left when the GPU was asked

static void ask_gpu(void) {
    uint16_t queued = 0, capacity = 0;
    lv_picogpu_lock();
    if (gpu_audio_get_state(&queued, &capacity, &s_underruns) && capacity == 0) {
        gpu_audio_config_in_vram(RATE, 1, lv_picogpu_reserved(), SOUND_BUFFER); // the GPU has been reset, or this is the start
        gpu_audio_get_state(&queued, &capacity, &s_underruns);
    }
    s_since = esp_timer_get_time(); // later than the answer
    lv_picogpu_unlock();
    if (queued < s_least) s_least = queued;
    s_queued = queued + CLOCK_ERROR;
    s_capacity = capacity;
}

int platform_audio_wanted(void) {
    const int64_t now = esp_timer_get_time();
    uint32_t played = (uint32_t)((now - s_since) * RATE / 1000000);
    if (played >= s_queued) { // empty, and the next samples take a moment to arrive
        s_since = now;
        s_queued = 2 * CLOCK_ERROR + RATE / 500;
        played = 0;
    }
    const uint32_t left = s_queued - played;
    return s_capacity > left ? (int)(s_capacity - left) : 0;
}

void platform_audio_write(const int16_t *samples, int count) {
    lv_picogpu_lock();
    gpu_audio_write(samples, (uint32_t)count);
    gpu_batch_flush();
    lv_picogpu_unlock();
    s_queued += (uint32_t)count;
}

static void audio_task(void *) {
    for (uint32_t i = 0;; i++) {
        if (i % 200 == 0) ask_gpu();
        s_fill();
        vTaskDelay(pdMS_TO_TICKS(5));
    }
}

void platform_audio_start(void (*fill)(void)) {
    s_fill = fill;
    xTaskCreatePinnedToCore(audio_task, "audio", 4096, nullptr, 5, nullptr, 0);
}

static int write_serial(void *, const char *text, int len) {
    Serial.write((const uint8_t *)text, (size_t)len);
    return len;
}

void setup() {
    Serial.begin(115200);
    Serial.setTxTimeoutMs(0); // drop text that nobody reads instead of waiting
    pinMode(BUTTON_PIN, INPUT_PULLUP);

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
    every_ms.callback = [](void *) { lv_port_indev_sample(); };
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
           (unsigned)s_underruns, (unsigned)s_least, (unsigned)now.lost_transfers, (unsigned)now.restarts, (unsigned)ESP.getFreeHeap());
    old = now;
    video = frames;
    from = millis();
    longest = loops = 0;
    s_least = UINT32_MAX;
}

void loop() {
    const uint32_t start = micros();
    demo_loop();
    report(micros() - start);
}
#else
void loop() { demo_loop(); }
#endif
