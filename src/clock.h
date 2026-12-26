#ifndef CLOCK_H
#define CLOCK_H
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct { int year, month, day, hour, minute, second, weekday; } clock_time_t; /* weekday: 0 = Sunday */

/* Local time. false: nobody has set the clock yet */
bool clock_now(clock_time_t *t);
bool clock_set(int year, int month, int day, int hour, int minute, int second); /* false: no such time */
const char *clock_weekday(int weekday);
const char *clock_month(int month);

#ifdef __cplusplus
}
#endif

#endif /* CLOCK_H */
