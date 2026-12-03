/**
 * @file clock_driver.h
 *
 * Simulator glue: reads NTP packets from UDP and keeps the clock subjects up
 * to date. Call after the UI is created, while holding the LVGL lock.
 */

#ifndef CLOCK_DRIVER_H
#define CLOCK_DRIVER_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @param tz_posix  POSIX time zone, e.g. "EST5EDT,M3.2.0,M11.1.0"
 */
void clock_driver_init(const char * tz_posix);

/** Current UTC seconds, corrected by the last NTP packet. */
int64_t clock_driver_now_utc(void);

#ifdef __cplusplus
}
#endif

#endif /* CLOCK_DRIVER_H */
