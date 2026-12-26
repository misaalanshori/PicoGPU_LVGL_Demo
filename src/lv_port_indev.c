#include "lv_port_indev.h"
#include "platform.h"

static int press_count = 0;
static int release_count = 0;
static bool debounced_state = false;

// Changes of the button that demo_loop() has not seen yet
#define MAX_CHANGES 16
static struct { uint32_t time_ms; bool pressed; } changes[MAX_CHANGES];
static uint32_t changes_in, changes_out;

// Called every millisecond, however long the main loop takes for a picture
void lv_port_indev_sample(void) {
    const bool before = debounced_state;
    bool raw = platform_button_down();

    if (raw) {
        release_count = 0;
        if (press_count < 10) {
            press_count++;
        }
        if (press_count >= 5) {
            debounced_state = true;
        }
    } else {
        press_count = 0;
        if (release_count < 10) {
            release_count++;
        }
        if (release_count >= 5) {
            debounced_state = false;
        }
    }

    if (debounced_state != before && changes_in - __atomic_load_n(&changes_out, __ATOMIC_ACQUIRE) < MAX_CHANGES) {
        changes[changes_in % MAX_CHANGES].time_ms = time_us_32() / 1000;
        changes[changes_in % MAX_CHANGES].pressed = debounced_state;
        __atomic_store_n(&changes_in, changes_in + 1, __ATOMIC_RELEASE);
    }
}

bool lv_port_indev_next_change(bool *pressed, uint32_t *time_ms) {
    if (changes_out == __atomic_load_n(&changes_in, __ATOMIC_ACQUIRE)) return false;
    *pressed = changes[changes_out % MAX_CHANGES].pressed;
    *time_ms = changes[changes_out % MAX_CHANGES].time_ms;
    __atomic_store_n(&changes_out, changes_out + 1, __ATOMIC_RELEASE);
    return true;
}

// LVGL read callback
static void button_read(lv_indev_t *indev, lv_indev_data_t *data) {
    (void)indev;
    // Handled in main.c loop using precise press durations and groups
    data->state = LV_INDEV_STATE_RELEASED;
}

void lv_port_indev_init(void) {
    // Create default group
    lv_group_t *g = lv_group_create();
    lv_group_set_default(g);

    // Register button in LVGL as a keypad navigation device
    lv_indev_t *indev = lv_indev_create();
    lv_indev_set_type(indev, LV_INDEV_TYPE_KEYPAD);
    lv_indev_set_read_cb(indev, button_read);
    lv_indev_set_group(indev, g);
}
