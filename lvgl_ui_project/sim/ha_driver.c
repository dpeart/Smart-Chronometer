/**
 * @file ha_driver.c
 */

#include "ha_driver.h"

#include <stdio.h>
#include <string.h>

#include "lvgl.h"
#include "cJSON.h"
#include "clock_temps.h"
#include "config_store.h"
#include "ha.h"
#include "http_get.h"

#define POLL_MS (60 * 1000)
#define STALE_MS (10 * 60 * 1000)      /* older readings fall back to the forecast */
#define APPLY_PERIOD_MS 1000
#define REPLY_SIZE 8192

enum { SENSOR_INDOOR, SENSOR_OUTDOOR, SENSOR_COUNT };

typedef struct {
    bool configured;
    char entity[CONFIG_HA_ENTITY_MAX];
    bool have_value;
    double value_f;
    unsigned long long updated_at;     /* tick ms of the last good reading */
    char message[128];
} sensor_state_t;

#ifdef _WIN32

#include <windows.h>

static CRITICAL_SECTION lock;
static sensor_state_t sensors[SENSOR_COUNT];

/* Explains a failed request in words the config page can show. */
static void describe_http_failure(int status, char * out, size_t cap)
{
    switch(status) {
        case 0:   snprintf(out, cap, "Could not reach Home Assistant"); break;
        case 401: snprintf(out, cap, "Access token was refused (401)"); break;
        case 404: snprintf(out, cap, "Entity not found in Home Assistant (404)"); break;
        case 200: snprintf(out, cap, "Reply too large to read"); break;
        default:  snprintf(out, cap, "Home Assistant answered HTTP %d", status); break;
    }
}

static void poll_sensor(int index, const app_config_t * cfg, const char * entity)
{
    static char reply[REPLY_SIZE];
    sensor_state_t next;

    EnterCriticalSection(&lock);
    next = sensors[index];
    LeaveCriticalSection(&lock);

    /* A different sensor's old reading must not be shown under the new name. */
    if(strcmp(next.entity, entity) != 0) {
        memset(&next, 0, sizeof next);
        snprintf(next.entity, sizeof next.entity, "%s", entity);
    }
    next.configured = config_ha_ready(cfg) && entity[0] != '\0';

    if(!next.configured) {
        next.have_value = false;
        snprintf(next.message, sizeof next.message, "Not set up");
    } else {
        ha_endpoint_t ep;
        char path[160];
        int status = 0;
        double temp_f;

        if(!ha_parse_base_url(cfg->ha_url, &ep) || ha_state_path(path, sizeof path, entity) < 0) {
            snprintf(next.message, sizeof next.message, "Invalid address or entity ID");
        } else if(!http_get_ex(ep.host, ep.port, path, ep.secure, cfg->ha_token, reply, sizeof reply, &status)) {
            describe_http_failure(status, next.message, sizeof next.message);
        } else {
            ha_reading_status_t r = ha_parse_temperature_f(reply, &temp_f);
            if(r == HA_READING_OK) {
                next.have_value = true;
                next.value_f = temp_f;
                next.updated_at = GetTickCount64();
            }
            snprintf(next.message, sizeof next.message, "%s", ha_reading_status_text(r));
        }
        printf("Home Assistant: %s: %s\n", entity, next.message);
    }

    EnterCriticalSection(&lock);
    sensors[index] = next;
    LeaveCriticalSection(&lock);
}

/* Network I/O stays off the LVGL thread. After each round the worker waits
 * POLL_MS, but a saved settings change starts the next round at once. */
static DWORD WINAPI poll_thread(LPVOID unused)
{
    (void)unused;
    for(;;) {
        app_config_t cfg;
        unsigned version = config_store_version();
        config_store_get(&cfg);

        poll_sensor(SENSOR_INDOOR, &cfg, cfg.ha_indoor_entity);
        poll_sensor(SENSOR_OUTDOOR, &cfg, cfg.ha_outdoor_entity);

        for(int waited = 0; waited < POLL_MS && config_store_version() == version; waited += 250) {
            Sleep(250);
        }
    }
}

static bool fresh(const sensor_state_t * s, unsigned long long now)
{
    return s->configured && s->have_value && now - s->updated_at < STALE_MS;
}

static void apply_cb(lv_timer_t * timer)
{
    LV_UNUSED(timer);
    sensor_state_t copy[SENSOR_COUNT];

    EnterCriticalSection(&lock);
    memcpy(copy, sensors, sizeof copy);
    LeaveCriticalSection(&lock);

    unsigned long long now = GetTickCount64();
    const sensor_state_t * in = &copy[SENSOR_INDOOR];
    const sensor_state_t * out = &copy[SENSOR_OUTDOOR];
    clock_temps_set_ha_indoor(in->configured, fresh(in, now), in->value_f);
    clock_temps_set_ha_outdoor(fresh(out, now), out->value_f);
}

void ha_driver_init(void)
{
    InitializeCriticalSection(&lock);
    lv_timer_create(apply_cb, APPLY_PERIOD_MS, NULL);

    HANDLE thread = CreateThread(NULL, 0, poll_thread, NULL, 0, NULL);
    if(thread) CloseHandle(thread);
    else printf("Home Assistant: could not start the polling thread\n");
}

static cJSON * sensor_json(const sensor_state_t * s, unsigned long long now)
{
    cJSON * o = cJSON_CreateObject();
    cJSON_AddBoolToObject(o, "configured", s->configured);
    cJSON_AddStringToObject(o, "entity", s->entity);
    if(s->have_value) {
        cJSON_AddNumberToObject(o, "temperature_f", s->value_f);
        cJSON_AddNumberToObject(o, "age_s", (double)((now - s->updated_at) / 1000));
    }
    cJSON_AddBoolToObject(o, "in_use", fresh(s, now));
    cJSON_AddStringToObject(o, "message", s->message[0] ? s->message : "Waiting for first reading");
    return o;
}

char * ha_driver_status_json(void)
{
    sensor_state_t copy[SENSOR_COUNT];
    EnterCriticalSection(&lock);
    memcpy(copy, sensors, sizeof copy);
    LeaveCriticalSection(&lock);

    unsigned long long now = GetTickCount64();
    cJSON * root = cJSON_CreateObject();
    if(root == NULL) return NULL;
    cJSON_AddItemToObject(root, "indoor", sensor_json(&copy[SENSOR_INDOOR], now));
    cJSON_AddItemToObject(root, "outdoor", sensor_json(&copy[SENSOR_OUTDOOR], now));
    cJSON_AddStringToObject(root, "config_file", config_store_path());
    char * out = cJSON_Print(root);
    cJSON_Delete(root);
    return out;
}

#else

/* No HTTP client off Windows yet; the clock face keeps the forecast. */
void ha_driver_init(void)
{
}

char * ha_driver_status_json(void)
{
    cJSON * root = cJSON_CreateObject();
    if(root == NULL) return NULL;
    cJSON_AddStringToObject(root, "message", "Home Assistant needs the Windows simulator");
    char * out = cJSON_Print(root);
    cJSON_Delete(root);
    return out;
}

#endif
