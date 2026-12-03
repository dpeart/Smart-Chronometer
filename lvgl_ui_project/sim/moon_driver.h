/**
 * @file moon_driver.h
 *
 * Simulator glue: keeps the moon shadow image and illumination label in step
 * with the clock. Call after the UI is created, while holding the LVGL lock.
 */

#ifndef MOON_DRIVER_H
#define MOON_DRIVER_H

#ifdef __cplusplus
extern "C" {
#endif

void moon_driver_init(void);

#ifdef __cplusplus
}
#endif

#endif /* MOON_DRIVER_H */
