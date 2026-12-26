#include "lv_port_disp.h"
#include "platform.h"
#include "lv_picogpu_esp32.h"

#include <stdio.h>

// 640x360 in the middle of a 640x480 HDMI picture, 8 bits per pixel: the same as
// the original's framebuffer and scanline callback.
void lv_port_disp_init(void) {
    const lv_picogpu_esp32_config_t wiring = LV_PICOGPU_ESP32_CONFIG_DEFAULT();
    const lv_picogpu_config_t config = {
        .profile = GPU_PROFILE_640x480_SINGLE,
        .hor_res = 640,
        .ver_res = 360,
        .reserve = SOUND_BUFFER,
    };
    const lv_picogpu_port_t *port = lv_picogpu_esp32_init(&wiring);
    if (!port || !lv_picogpu_create(port, &config)) {
        printf("[main] ERROR: no PicoGPU found!\r\n");
        return;
    }
    printf("[main] PicoGPU ready, SPI at %.1f MHz\r\n", lv_picogpu_esp32_clock() / 1e6);
}
