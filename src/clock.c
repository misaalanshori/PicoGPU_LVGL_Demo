#include "clock.h"
#include "platform.h"

#include <stdint.h>

static bool known;
static int32_t day;       /* days since 1970-01-01 */
static uint32_t ms_today;
static uint32_t last;     /* time_ms() of the last look */

/* Howard Hinnant's days_from_civil() and its opposite */
static int32_t to_days(int y, int m, int d) {
    y -= m <= 2;
    const int era = y / 400, yoe = y - era * 400, doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    return era * 146097 + yoe * 365 + yoe / 4 - yoe / 100 + doy - 719468;
}

static void from_days(int32_t z, clock_time_t *t) {
    z += 719468;
    const int era = z / 146097, doe = z - era * 146097, yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    const int doy = doe - (365 * yoe + yoe / 4 - yoe / 100), mp = (5 * doy + 2) / 153;
    t->day   = doy - (153 * mp + 2) / 5 + 1;
    t->month = mp < 10 ? mp + 3 : mp - 9;
    t->year  = yoe + era * 400 + (t->month <= 2);
}

bool clock_set(int year, int month, int d, int hour, int minute, int second) {
    static const uint8_t length[12] = { 31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    if (year < 2000 || year > 2100 || month < 1 || month > 12 || d < 1 || d > length[month - 1]) return false;
    if (hour < 0 || hour > 23 || minute < 0 || minute > 59 || second < 0 || second > 59) return false;
    day = to_days(year, month, d);
    ms_today = (uint32_t)((hour * 60 + minute) * 60 + second) * 1000u;
    last = time_ms();
    known = true;
    return true;
}

bool clock_now(clock_time_t *t) {
    if (!known) return false;
    const uint32_t now = time_ms();
    ms_today += now - last;
    last = now;
    while (ms_today >= 86400000u) { ms_today -= 86400000u; day++; }
    from_days(day, t);
    t->weekday = (int)((day + 4) % 7);
    t->hour    = (int)(ms_today / 3600000u);
    t->minute  = (int)(ms_today / 60000u % 60u);
    t->second  = (int)(ms_today / 1000u % 60u);
    return true;
}

const char *clock_weekday(int weekday) {
    static const char *const names[7] = { "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday" };
    return names[weekday % 7];
}

const char *clock_month(int month) {
    static const char *const names[12] = { "January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December" };
    return names[(month + 11) % 12];
}
