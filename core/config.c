/**
 * @file config.c
 */

#include "config.h"

#include <stdio.h>
#include <string.h>

#include "cJSON.h"
#include "ha.h"
#include "location_config.h"

void config_set_defaults(app_config_t * cfg)
{
    memset(cfg, 0, sizeof *cfg);
    cfg->location_auto = LOCATION_AUTO_DETECT ? true : false;
    snprintf(cfg->city, sizeof cfg->city, "%s", LOCATION_DEFAULT_CITY);
    cfg->latitude = LOCATION_LATITUDE;
    cfg->longitude = LOCATION_LONGITUDE;
}

static bool fail(char * err, size_t cap, const char * msg)
{
    if(err && cap) snprintf(err, cap, "%s", msg);
    return false;
}

/* Copies a string field when the key is present. Returns false (with `err`
 * set) when the value is not a string or does not fit. */
static bool take_string(const cJSON * root, const char * key, char * dst, size_t cap,
                        bool * present, char * err, size_t err_cap)
{
    const cJSON * item = cJSON_GetObjectItemCaseSensitive(root, key);
    *present = false;
    if(item == NULL) return true;
    if(!cJSON_IsString(item)) {
        char msg[96];
        snprintf(msg, sizeof msg, "%s must be text", key);
        return fail(err, err_cap, msg);
    }
    if(strlen(item->valuestring) >= cap) {
        char msg[96];
        snprintf(msg, sizeof msg, "%s is too long", key);
        return fail(err, err_cap, msg);
    }
    snprintf(dst, cap, "%s", item->valuestring);
    *present = true;
    return true;
}

static bool take_number(const cJSON * root, const char * key, double * dst, char * err, size_t err_cap)
{
    const cJSON * item = cJSON_GetObjectItemCaseSensitive(root, key);
    if(item == NULL) return true;
    if(!cJSON_IsNumber(item)) {
        char msg[96];
        snprintf(msg, sizeof msg, "%s must be a number", key);
        return fail(err, err_cap, msg);
    }
    *dst = item->valuedouble;
    return true;
}

/* Users paste values with stray spaces; none of these fields may contain one at the ends. */
static void trim(char * s)
{
    size_t len = strlen(s);
    while(len > 0 && (s[len - 1] == ' ' || s[len - 1] == '\t')) s[--len] = '\0';
    size_t start = 0;
    while(s[start] == ' ' || s[start] == '\t') start++;
    if(start) memmove(s, s + start, len - start + 1);
}

static bool validate(const app_config_t * c, char * err, size_t cap)
{
    if(!(c->latitude >= -90.0 && c->latitude <= 90.0)) return fail(err, cap, "Latitude must be between -90 and 90");
    if(!(c->longitude >= -180.0 && c->longitude <= 180.0)) return fail(err, cap, "Longitude must be between -180 and 180");
    if(!c->location_auto && c->city[0] == '\0') return fail(err, cap, "Enter a city name for the manual location");

    ha_endpoint_t ep;
    if(c->ha_url[0] && !ha_parse_base_url(c->ha_url, &ep))
        return fail(err, cap, "Home Assistant address must look like http://192.168.1.10:8123");
    if(c->ha_token[0] && !ha_token_valid(c->ha_token))
        return fail(err, cap, "Access token contains spaces or invalid characters");
    if(c->ha_indoor_entity[0] && !ha_entity_id_valid(c->ha_indoor_entity))
        return fail(err, cap, "Indoor sensor must be an entity ID such as sensor.living_room_temperature");
    if(c->ha_outdoor_entity[0] && !ha_entity_id_valid(c->ha_outdoor_entity))
        return fail(err, cap, "Outdoor sensor must be an entity ID such as sensor.outdoor_temperature");

    bool any_entity = c->ha_indoor_entity[0] || c->ha_outdoor_entity[0];
    if(any_entity && (!c->ha_url[0] || !c->ha_token[0]))
        return fail(err, cap, "Sensors need a Home Assistant address and access token");
    return true;
}

bool config_apply_json(app_config_t * cfg, const char * json, char * err, size_t err_cap)
{
    if(err && err_cap) err[0] = '\0';

    cJSON * root = cJSON_Parse(json);
    if(!cJSON_IsObject(root)) {
        cJSON_Delete(root);
        return fail(err, err_cap, "Settings must be a JSON object");
    }

    app_config_t next = *cfg;
    bool ok = false;
    bool present;
    char token[CONFIG_HA_TOKEN_MAX] = "";

    const cJSON * autodetect = cJSON_GetObjectItemCaseSensitive(root, "location_auto");
    if(autodetect != NULL) {
        if(!cJSON_IsBool(autodetect)) {
            fail(err, err_cap, "location_auto must be true or false");
            goto done;
        }
        next.location_auto = cJSON_IsTrue(autodetect);
    }

    if(!take_string(root, "city", next.city, sizeof next.city, &present, err, err_cap)) goto done;
    if(present) trim(next.city);
    if(!take_number(root, "latitude", &next.latitude, err, err_cap)) goto done;
    if(!take_number(root, "longitude", &next.longitude, err, err_cap)) goto done;

    if(!take_string(root, "ha_url", next.ha_url, sizeof next.ha_url, &present, err, err_cap)) goto done;
    if(present) trim(next.ha_url);
    if(!take_string(root, "ha_indoor_entity", next.ha_indoor_entity, sizeof next.ha_indoor_entity,
                    &present, err, err_cap)) goto done;
    if(present) trim(next.ha_indoor_entity);
    if(!take_string(root, "ha_outdoor_entity", next.ha_outdoor_entity, sizeof next.ha_outdoor_entity,
                    &present, err, err_cap)) goto done;
    if(present) trim(next.ha_outdoor_entity);

    /* The page never receives the token, so an empty field means "keep it". */
    if(!take_string(root, "ha_token", token, sizeof token, &present, err, err_cap)) goto done;
    if(present) {
        trim(token);
        if(token[0]) snprintf(next.ha_token, sizeof next.ha_token, "%s", token);
    }
    const cJSON * clear = cJSON_GetObjectItemCaseSensitive(root, "ha_token_clear");
    if(cJSON_IsTrue(clear)) next.ha_token[0] = '\0';

    if(!validate(&next, err, err_cap)) goto done;

    *cfg = next;
    ok = true;

done:
    cJSON_Delete(root);
    return ok;
}

char * config_to_json(const app_config_t * cfg, bool include_token)
{
    cJSON * root = cJSON_CreateObject();
    if(root == NULL) return NULL;

    cJSON_AddBoolToObject(root, "location_auto", cfg->location_auto);
    cJSON_AddStringToObject(root, "city", cfg->city);
    cJSON_AddNumberToObject(root, "latitude", cfg->latitude);
    cJSON_AddNumberToObject(root, "longitude", cfg->longitude);
    cJSON_AddStringToObject(root, "ha_url", cfg->ha_url);
    if(include_token) cJSON_AddStringToObject(root, "ha_token", cfg->ha_token);
    else cJSON_AddBoolToObject(root, "ha_token_set", cfg->ha_token[0] != '\0');
    cJSON_AddStringToObject(root, "ha_indoor_entity", cfg->ha_indoor_entity);
    cJSON_AddStringToObject(root, "ha_outdoor_entity", cfg->ha_outdoor_entity);

    char * out = cJSON_Print(root);
    cJSON_Delete(root);
    return out;
}

void config_json_free(char * json)
{
    cJSON_free(json);
}

bool config_ha_ready(const app_config_t * cfg)
{
    return cfg->ha_url[0] != '\0' && cfg->ha_token[0] != '\0';
}
