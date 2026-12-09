/**
 * @file config_store.h
 *
 * Simulator glue: holds the clock's settings (core/config.h) and saves them as
 * JSON in %APPDATA%\SmartChronometer\config.json, outside the repository,
 * because the file holds the Home Assistant token. Safe to call from any
 * thread. The ESP32 build will keep the same JSON in NVS instead.
 *
 * Set SMART_CHRONOMETER_CONFIG to another file to use it instead, e.g. for
 * tests, so they never read or overwrite the real settings.
 */

#ifndef CONFIG_STORE_H
#define CONFIG_STORE_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stddef.h>

#include "config.h"

/** Load the saved settings, or the defaults when there are none. Call once at startup. */
void config_store_init(void);

/** Copy the current settings. */
void config_store_get(app_config_t * out);

/** Increases with every saved change, so drivers can notice one by polling. */
unsigned config_store_version(void);

/**
 * Apply a JSON object of changes (see config_apply_json) and save the result.
 * @return false with `err` set when the changes are invalid or cannot be saved;
 *         the settings are then unchanged
 */
bool config_store_update(const char * json, char * err, size_t err_cap);

/** Where the settings file is, for messages. */
const char * config_store_path(void);

#ifdef __cplusplus
}
#endif

#endif /* CONFIG_STORE_H */
