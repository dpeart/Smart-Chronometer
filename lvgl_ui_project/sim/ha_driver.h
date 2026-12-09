/**
 * @file ha_driver.h
 *
 * Simulator glue: polls the Home Assistant indoor and outdoor temperature
 * sensors named in the settings on a worker thread, and passes the readings to
 * the clock face from the LVGL thread. Call init after the UI is created and
 * config_store_init(), while holding the LVGL lock.
 */

#ifndef HA_DRIVER_H
#define HA_DRIVER_H

#ifdef __cplusplus
extern "C" {
#endif

void ha_driver_init(void);

/**
 * The sensors' last results as JSON, for the config page. Safe from any
 * thread. Free with config_json_free(). NULL when out of memory.
 */
char * ha_driver_status_json(void);

#ifdef __cplusplus
}
#endif

#endif /* HA_DRIVER_H */
