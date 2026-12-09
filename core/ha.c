/**
 * @file ha.c
 */

#include "ha.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cJSON.h"

#define STATES_PREFIX "/api/states/"

static bool prefix_nocase(const char * s, const char * prefix)
{
    for(; *prefix; s++, prefix++) {
        if(tolower((unsigned char)*s) != *prefix) return false;
    }
    return true;
}

/* Host names and IPv4 addresses only; anything else could break the request. */
static bool host_char_ok(char c)
{
    return isalnum((unsigned char)c) || c == '.' || c == '-';
}

bool ha_parse_base_url(const char * url, ha_endpoint_t * out)
{
    if(url == NULL) return false;

    ha_endpoint_t ep;
    memset(&ep, 0, sizeof ep);

    const char * p = url;
    if(prefix_nocase(p, "https://")) {
        ep.secure = true;
        p += 8;
    } else if(prefix_nocase(p, "http://")) {
        p += 7;
    } else if(strstr(p, "://") != NULL) {
        return false;   /* some other scheme */
    }

    size_t host_len = 0;
    while(p[host_len] && host_char_ok(p[host_len])) host_len++;
    if(host_len == 0 || host_len >= sizeof ep.host) return false;
    if(p[0] == '.' || p[0] == '-') return false;
    memcpy(ep.host, p, host_len);
    p += host_len;

    ep.port = ep.secure ? 443 : 80;
    if(*p == ':') {
        p++;
        if(!isdigit((unsigned char)*p)) return false;
        long port = 0;
        while(isdigit((unsigned char)*p)) {
            port = port * 10 + (*p - '0');
            if(port > 65535) return false;
            p++;
        }
        if(port == 0) return false;
        ep.port = (uint16_t)port;
    }

    if(*p == '/') p++;
    if(*p != '\0') return false;   /* a path, query, user info or bad character */

    *out = ep;
    return true;
}

bool ha_entity_id_valid(const char * id)
{
    if(id == NULL) return false;

    int dots = 0;
    size_t len = 0;
    for(const char * p = id; *p; p++, len++) {
        char c = *p;
        if(c == '.') {
            if(p == id || p[1] == '\0') return false;
            dots++;
        } else if(!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_')) {
            return false;
        }
    }
    return dots == 1 && len < 96;
}

bool ha_token_valid(const char * token)
{
    if(token == NULL || token[0] == '\0') return false;
    size_t len = 0;
    for(const char * p = token; *p; p++, len++) {
        if(*p < 0x21 || *p > 0x7e) return false;  /* no spaces, CR or LF: header-safe */
    }
    return len < 512;
}

int ha_state_path(char * out, size_t cap, const char * entity_id)
{
    if(!ha_entity_id_valid(entity_id)) return -1;
    int n = snprintf(out, cap, STATES_PREFIX "%s", entity_id);
    if(n < 0 || (size_t)n >= cap) return -1;
    return n;
}

/* A number with nothing after it, so "21.5" passes and "21.5 C" or "" do not. */
static bool parse_number(const char * s, double * out)
{
    if(s == NULL || *s == '\0') return false;
    char * end = NULL;
    double v = strtod(s, &end);
    if(end == s || *end != '\0') return false;
    if(!(v == v)) return false;     /* NaN */
    *out = v;
    return true;
}

ha_reading_status_t ha_parse_temperature_f(const char * json, double * out_f)
{
    cJSON * root = cJSON_Parse(json);
    if(root == NULL) return HA_READING_BAD_REPLY;

    ha_reading_status_t status = HA_READING_BAD_REPLY;
    const cJSON * state = cJSON_GetObjectItemCaseSensitive(root, "state");
    const cJSON * attrs = cJSON_GetObjectItemCaseSensitive(root, "attributes");
    const cJSON * unit = cJSON_IsObject(attrs)
                         ? cJSON_GetObjectItemCaseSensitive(attrs, "unit_of_measurement") : NULL;

    if(!cJSON_IsString(state)) goto done;

    if(strcmp(state->valuestring, "unavailable") == 0 || strcmp(state->valuestring, "unknown") == 0) {
        status = HA_READING_UNAVAILABLE;
        goto done;
    }

    double value;
    if(!parse_number(state->valuestring, &value)) {
        status = HA_READING_NOT_NUMERIC;
        goto done;
    }

    /* Home Assistant reports temperatures in the sensor's own unit. */
    const char * u = cJSON_IsString(unit) ? unit->valuestring : "";
    double f;
    if(strcmp(u, "°F") == 0 || strcmp(u, "F") == 0) f = value;
    else if(strcmp(u, "°C") == 0 || strcmp(u, "C") == 0) f = value * 9.0 / 5.0 + 32.0;
    else if(strcmp(u, "K") == 0) f = (value - 273.15) * 9.0 / 5.0 + 32.0;
    else {
        status = HA_READING_BAD_UNIT;
        goto done;
    }

    *out_f = f;
    status = HA_READING_OK;

done:
    cJSON_Delete(root);
    return status;
}

const char * ha_reading_status_text(ha_reading_status_t status)
{
    switch(status) {
        case HA_READING_OK:          return "OK";
        case HA_READING_UNAVAILABLE: return "Sensor is unavailable in Home Assistant";
        case HA_READING_NOT_NUMERIC: return "Sensor state is not a number";
        case HA_READING_BAD_UNIT:    return "Sensor is not a temperature (unit must be °C, °F or K)";
        case HA_READING_BAD_REPLY:   return "Reply is not a Home Assistant state";
    }
    return "Unknown";
}
