#ifndef LV_PORT_INDEV_H
#define LV_PORT_INDEV_H

#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl.h"
#include <stdbool.h>
#include <stdint.h>

void lv_port_indev_init(void);

// Look at the button. The platform calls this once per millisecond.
void lv_port_indev_sample(void);

// The next change of the debounced button and when it happened; false: no more
bool lv_port_indev_next_change(bool *pressed, uint32_t *time_ms);

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif /*LV_PORT_INDEV_H*/
