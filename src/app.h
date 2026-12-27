#ifndef APP_H
#define APP_H
/* Apps, how they are opened and closed, and what the button and the remote tell them. */

#include "lvgl.h"
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT,
    KEY_OK,     /* press what is selected, or the app's action */
    KEY_BACK,   /* to where the app was opened */
    KEY_HOME,
    KEY_CLICK,  /* the button on the board: the app's action, or select the next thing */
    KEY_COUNT
} app_key_t;

typedef struct app app_t;
struct app {
    const char *id;                 /* in commands of the remote */
    const char *name;
    const char *about;              /* a few words */
    const char *symbol;             /* LV_SYMBOL_* */
    uint32_t color;                 /* of the icon, see ui.h */
    const char *action;             /* what a click does; NULL: selects the next thing */
    bool on_press;                  /* the action must not wait until the button is released */
    void (*open)(const app_t *app);
    void (*close)(void);
    void (*tick)(void);             /* 50 times per second... */
    bool fast;                      /* ...or as often as possible */
    bool (*key)(app_key_t key);     /* true: the app has dealt with it */
    void (*type)(char c);           /* text from the serial port or the remote */
    int arg;
};

/* The apps of the home screen and those in the GPU lab. */
extern const app_t home_apps[], lab_apps[];
extern const int home_app_count, lab_app_count;

void apps_start(void);
void app_open(const app_t *app);
void app_reopen(void);                  /* rebuild the active screen (e.g. after resolution change) */
const app_t *app_find(const char *id);  /* NULL: there is none */
const app_t *app_current(void);         /* NULL: the home screen */
void app_key(app_key_t key);
void app_tick(void);

/* Something that the remote shows has changed */
void app_changed(void);

/* One line from the remote or the serial port, see README.md */
void app_command(const char *line);

/* button.c: one button for everything */
void button_sample(void);  /* every millisecond, from anywhere */
void button_poll(void);    /* from the main loop */

/* What the GPU lab shows as its extra state: the slideshow is running */
bool lab_auto(void);
void lab_set_auto(bool on);

#ifdef __cplusplus
}
#endif

#endif /* APP_H */
