#ifndef REMOTE_H
#define REMOTE_H
/* The web page in web/index.html: remote_esp32.cpp, or test/platform_pc.c */

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum { REMOTE_OFF, REMOTE_CONNECTING, REMOTE_ONLINE } remote_state_t;
typedef struct {
    remote_state_t state;
    char network[33], ip[16], name[40]; /* name: "picogpu.local" */
    int signal;                         /* dBm */
    int visitors;                       /* open pages */
} remote_info_t;

void remote_start(const char *apps_json); /* the list of apps, for the page; it is not copied */
void remote_info(remote_info_t *info);

/* The next command that somebody sent, see app_command(). false: there is none. */
bool remote_poll(char *line, size_t size);

/* Tell all pages what the program is doing now */
void remote_publish(const char *state_json);

#ifdef __cplusplus
}
#endif

#endif /* REMOTE_H */
