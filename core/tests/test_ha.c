/**
 * @file test_ha.c
 *
 * Host tests for core/ha.c. Needs cJSON sources on the include path.
 */

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "ha.h"

static int failures = 0;

#define CHECK(cond) do { \
    if(!(cond)) { \
        printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        failures++; \
    } \
} while(0)

static void test_base_url(void)
{
    ha_endpoint_t ep;

    CHECK(ha_parse_base_url("http://192.168.1.10:8123", &ep));
    CHECK(strcmp(ep.host, "192.168.1.10") == 0 && ep.port == 8123 && !ep.secure);

    CHECK(ha_parse_base_url("homeassistant.local:8123/", &ep));
    CHECK(strcmp(ep.host, "homeassistant.local") == 0 && ep.port == 8123 && !ep.secure);

    CHECK(ha_parse_base_url("HTTPS://ha.example.com", &ep));
    CHECK(strcmp(ep.host, "ha.example.com") == 0 && ep.port == 443 && ep.secure);

    CHECK(ha_parse_base_url("http://ha", &ep) && ep.port == 80);

    memset(&ep, 0, sizeof ep);
    CHECK(!ha_parse_base_url("", &ep));
    CHECK(!ha_parse_base_url("ftp://host", &ep));
    CHECK(!ha_parse_base_url("http://host:0", &ep));
    CHECK(!ha_parse_base_url("http://host:65536", &ep));
    CHECK(!ha_parse_base_url("http://host:80x", &ep));
    CHECK(!ha_parse_base_url("http://host/lovelace", &ep));
    CHECK(!ha_parse_base_url("http://user@host", &ep));
    CHECK(!ha_parse_base_url("http://host name", &ep));
    CHECK(!ha_parse_base_url("http://ho\r\nst", &ep));
    CHECK(ep.host[0] == '\0');      /* untouched on failure */
}

static void test_entity_and_token(void)
{
    CHECK(ha_entity_id_valid("sensor.living_room_temperature"));
    CHECK(ha_entity_id_valid("sensor.t2"));
    CHECK(!ha_entity_id_valid(""));
    CHECK(!ha_entity_id_valid("sensor"));
    CHECK(!ha_entity_id_valid("sensor."));
    CHECK(!ha_entity_id_valid(".temp"));
    CHECK(!ha_entity_id_valid("sensor.a.b"));
    CHECK(!ha_entity_id_valid("Sensor.Temp"));
    CHECK(!ha_entity_id_valid("sensor.temp/../x"));

    CHECK(ha_token_valid("eyJhbGciOiJIUzI1NiJ9.abc-def_123"));
    CHECK(!ha_token_valid(""));
    CHECK(!ha_token_valid("abc def"));
    CHECK(!ha_token_valid("abc\r\nX-Evil: 1"));

    char path[64];
    CHECK(ha_state_path(path, sizeof path, "sensor.office") > 0);
    CHECK(strcmp(path, "/api/states/sensor.office") == 0);
    CHECK(ha_state_path(path, sizeof path, "bad id") == -1);
    CHECK(ha_state_path(path, 10, "sensor.office") == -1);
}

static bool near(double a, double b)
{
    return fabs(a - b) < 0.01;
}

static void test_temperature(void)
{
    double f = -999;

    /* Shape of a real /api/states reply, trimmed. */
    CHECK(ha_parse_temperature_f(
        "{\"entity_id\":\"sensor.office\",\"state\":\"71.6\",\"attributes\":"
        "{\"unit_of_measurement\":\"°F\",\"device_class\":\"temperature\"}}", &f) == HA_READING_OK);
    CHECK(near(f, 71.6));

    CHECK(ha_parse_temperature_f(
        "{\"state\":\"21.5\",\"attributes\":{\"unit_of_measurement\":\"°C\"}}", &f) == HA_READING_OK);
    CHECK(near(f, 70.7));

    CHECK(ha_parse_temperature_f(
        "{\"state\":\"-40\",\"attributes\":{\"unit_of_measurement\":\"°C\"}}", &f) == HA_READING_OK);
    CHECK(near(f, -40.0));

    CHECK(ha_parse_temperature_f(
        "{\"state\":\"300\",\"attributes\":{\"unit_of_measurement\":\"K\"}}", &f) == HA_READING_OK);
    CHECK(near(f, 80.33));

    f = 12345;
    CHECK(ha_parse_temperature_f(
        "{\"state\":\"unavailable\",\"attributes\":{\"unit_of_measurement\":\"°F\"}}", &f) == HA_READING_UNAVAILABLE);
    CHECK(ha_parse_temperature_f(
        "{\"state\":\"unknown\",\"attributes\":{}}", &f) == HA_READING_UNAVAILABLE);
    CHECK(ha_parse_temperature_f(
        "{\"state\":\"on\",\"attributes\":{\"unit_of_measurement\":\"°F\"}}", &f) == HA_READING_NOT_NUMERIC);
    CHECK(ha_parse_temperature_f(
        "{\"state\":\"\",\"attributes\":{\"unit_of_measurement\":\"°F\"}}", &f) == HA_READING_NOT_NUMERIC);
    CHECK(ha_parse_temperature_f(
        "{\"state\":\"45\",\"attributes\":{\"unit_of_measurement\":\"%\"}}", &f) == HA_READING_BAD_UNIT);
    CHECK(ha_parse_temperature_f(
        "{\"state\":\"45\",\"attributes\":{}}", &f) == HA_READING_BAD_UNIT);
    CHECK(ha_parse_temperature_f("{\"message\":\"Entity not found.\"}", &f) == HA_READING_BAD_REPLY);
    CHECK(ha_parse_temperature_f("401: Unauthorized", &f) == HA_READING_BAD_REPLY);
    CHECK(f == 12345);      /* untouched on failure */
}

int main(void)
{
    test_base_url();
    test_entity_and_token();
    test_temperature();

    if(failures == 0) {
        printf("All Home Assistant tests passed.\n");
        return 0;
    }
    printf("%d check(s) failed.\n", failures);
    return 1;
}
