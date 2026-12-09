/**
 * @file ha.h
 *
 * Home Assistant REST API helpers: checking the configured address, token and
 * entity IDs, and reading a temperature sensor's state. No sockets: the caller
 * sends GET <path> with "Authorization: Bearer <token>" and passes the reply here.
 */

#ifndef HA_H
#define HA_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define HA_HOST_MAX 96

typedef struct {
    char host[HA_HOST_MAX];
    uint16_t port;
    bool secure;        /* https */
} ha_endpoint_t;

typedef enum {
    HA_READING_OK = 0,
    HA_READING_UNAVAILABLE,     /* state is "unavailable" or "unknown" */
    HA_READING_NOT_NUMERIC,     /* state is not a number */
    HA_READING_BAD_UNIT,        /* not a temperature unit (°C, °F or K) */
    HA_READING_BAD_REPLY        /* not a Home Assistant state object */
} ha_reading_status_t;

/**
 * Read a base address such as "http://192.168.1.10:8123" or
 * "homeassistant.local:8123". The scheme is optional (http when left out); the
 * port defaults to 80 or 443. A trailing "/" is allowed, any other path is not.
 * `out` is only changed on success.
 */
bool ha_parse_base_url(const char * url, ha_endpoint_t * out);

/** "sensor.living_room_temperature": lowercase letters, digits and '_', one '.'. */
bool ha_entity_id_valid(const char * entity_id);

/** A long-lived access token: printable ASCII without spaces, so it is safe in a header. */
bool ha_token_valid(const char * token);

/**
 * "/api/states/<entity_id>".
 * @return the length written, or -1 if the entity ID is invalid or `cap` is too small
 */
int ha_state_path(char * out, size_t cap, const char * entity_id);

/**
 * Read the reply of GET /api/states/<entity_id> as a temperature in °F.
 * `out_f` is only changed when the result is HA_READING_OK.
 */
ha_reading_status_t ha_parse_temperature_f(const char * json, double * out_f);

/** Short English text for a status, for logs and the config page. */
const char * ha_reading_status_text(ha_reading_status_t status);

#ifdef __cplusplus
}
#endif

#endif /* HA_H */
