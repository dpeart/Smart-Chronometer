/**
 * @file weather_driver.h
 *
 * Simulator glue: fetches the forecast on a worker thread and updates the
 * weather subjects from the LVGL thread. Call after the UI is created, while
 * holding the LVGL lock.
 */

#ifndef WEATHER_DRIVER_H
#define WEATHER_DRIVER_H

#ifdef __cplusplus
extern "C" {
#endif

void weather_driver_init(void);

#ifdef __cplusplus
}
#endif

#endif /* WEATHER_DRIVER_H */
