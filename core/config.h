/**
 * @file config.h
 *
 * The clock's user settings: location and Home Assistant. Defaults come from
 * location_config.h. Settings travel as JSON, both to the config web page and
 * to storage (a file in the simulator, NVS on the ESP32). No storage or
 * sockets here.
 */

#ifndef CONFIG_H
#define CONFIG_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stddef.h>

#define CONFIG_CITY_MAX     48
#define CONFIG_HA_URL_MAX   128
#define CONFIG_HA_TOKEN_MAX 512
#define CONFIG_HA_ENTITY_MAX 96

typedef struct {
    /* Location. When location_auto is true the IP lookup decides, and the
     * fields below are only the fallback. */
    bool location_auto;
    char city[CONFIG_CITY_MAX];
    double latitude;
    double longitude;

    /* Home Assistant. Empty strings mean "not set". */
    char ha_url[CONFIG_HA_URL_MAX];
    char ha_token[CONFIG_HA_TOKEN_MAX];
    char ha_indoor_entity[CONFIG_HA_ENTITY_MAX];
    char ha_outdoor_entity[CONFIG_HA_ENTITY_MAX];
} app_config_t;

void config_set_defaults(app_config_t * cfg);

/**
 * Apply a JSON object of changes to `cfg`. Only the keys present change:
 * "location_auto", "city", "latitude", "longitude", "ha_url", "ha_token",
 * "ha_indoor_entity", "ha_outdoor_entity". An empty "ha_token" keeps the saved
 * token; "ha_token_clear": true removes it. The result is checked as a whole;
 * on any error `cfg` is unchanged and `err` says why.
 */
bool config_apply_json(app_config_t * cfg, const char * json, char * err, size_t err_cap);

/**
 * The settings as JSON, to free with config_json_free(). With include_token
 * false (for the web page) the token is left out and "ha_token_set" says
 * whether one is saved.
 */
char * config_to_json(const app_config_t * cfg, bool include_token);
void config_json_free(char * json);

/** True when an address and token are set, so Home Assistant can be asked. */
bool config_ha_ready(const app_config_t * cfg);

#ifdef __cplusplus
}
#endif

#endif /* CONFIG_H */
