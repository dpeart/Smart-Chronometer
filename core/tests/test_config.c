/**
 * @file test_config.c
 *
 * Host tests for core/config.c. Needs cJSON sources on the include path and
 * core/ha.c linked in.
 */

#include <stdio.h>
#include <string.h>

#include "config.h"
#include "location_config.h"

static int failures = 0;

#define CHECK(cond) do { \
    if(!(cond)) { \
        printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        failures++; \
    } \
} while(0)

#define TOKEN "eyJhbGciOiJIUzI1NiJ9.payload.sig"

static void test_defaults(void)
{
    app_config_t c;
    config_set_defaults(&c);
    CHECK(c.location_auto == (LOCATION_AUTO_DETECT != 0));
    CHECK(strcmp(c.city, LOCATION_DEFAULT_CITY) == 0);
    CHECK(c.ha_url[0] == '\0' && c.ha_token[0] == '\0');
    CHECK(!config_ha_ready(&c));
}

static void test_manual_location(void)
{
    app_config_t c;
    char err[128];
    config_set_defaults(&c);

    CHECK(config_apply_json(&c, "{\"location_auto\":false,\"city\":\"  Lexington \","
                                "\"latitude\":37.784,\"longitude\":-79.443}", err, sizeof err));
    CHECK(!c.location_auto);
    CHECK(strcmp(c.city, "Lexington") == 0);
    CHECK(c.latitude > 37.78 && c.latitude < 37.79);

    /* Partial update leaves the rest alone. */
    CHECK(config_apply_json(&c, "{\"latitude\":38}", err, sizeof err));
    CHECK(strcmp(c.city, "Lexington") == 0 && c.latitude == 38);
}

static void test_rejects_bad_values_unchanged(void)
{
    app_config_t c, before;
    char err[128];
    config_set_defaults(&c);
    before = c;

    CHECK(!config_apply_json(&c, "{\"latitude\":91}", err, sizeof err));
    CHECK(strstr(err, "Latitude") != NULL);
    CHECK(!config_apply_json(&c, "{\"longitude\":\"-79\"}", err, sizeof err));
    CHECK(!config_apply_json(&c, "{\"location_auto\":false,\"city\":\"\"}", err, sizeof err));
    CHECK(!config_apply_json(&c, "{\"location_auto\":\"no\"}", err, sizeof err));
    CHECK(!config_apply_json(&c, "{\"ha_url\":\"http://ha/lovelace\"}", err, sizeof err));
    CHECK(!config_apply_json(&c, "[1,2]", err, sizeof err));
    CHECK(!config_apply_json(&c, "not json", err, sizeof err));

    /* A valid change in the same request is not applied either. */
    CHECK(!config_apply_json(&c, "{\"city\":\"Elsewhere\",\"latitude\":200}", err, sizeof err));
    CHECK(memcmp(&c, &before, sizeof c) == 0);
}

static void test_home_assistant(void)
{
    app_config_t c;
    char err[128];
    config_set_defaults(&c);

    /* Sensors without an address and token are refused. */
    CHECK(!config_apply_json(&c, "{\"ha_indoor_entity\":\"sensor.office\"}", err, sizeof err));

    CHECK(config_apply_json(&c, "{\"ha_url\":\"http://192.168.1.10:8123\",\"ha_token\":\"" TOKEN "\","
                                "\"ha_indoor_entity\":\"sensor.office\"}", err, sizeof err));
    CHECK(config_ha_ready(&c));
    CHECK(strcmp(c.ha_token, TOKEN) == 0);

    /* An empty token from the page keeps the saved one. */
    CHECK(config_apply_json(&c, "{\"ha_token\":\"\",\"ha_outdoor_entity\":\"sensor.porch\"}", err, sizeof err));
    CHECK(strcmp(c.ha_token, TOKEN) == 0);
    CHECK(strcmp(c.ha_outdoor_entity, "sensor.porch") == 0);

    /* Bad token characters (header injection) are refused. */
    CHECK(!config_apply_json(&c, "{\"ha_token\":\"abc\\r\\nX: 1\"}", err, sizeof err));
    CHECK(!config_apply_json(&c, "{\"ha_indoor_entity\":\"Office Temp\"}", err, sizeof err));

    /* Clearing the token while sensors remain is refused; clearing all of it works. */
    CHECK(!config_apply_json(&c, "{\"ha_token_clear\":true}", err, sizeof err));
    CHECK(config_apply_json(&c, "{\"ha_token_clear\":true,\"ha_url\":\"\",\"ha_indoor_entity\":\"\","
                                "\"ha_outdoor_entity\":\"\"}", err, sizeof err));
    CHECK(!config_ha_ready(&c) && c.ha_token[0] == '\0');
}

static void test_json_round_trip(void)
{
    app_config_t c, loaded;
    char err[128];
    config_set_defaults(&c);
    CHECK(config_apply_json(&c, "{\"location_auto\":false,\"city\":\"Goshen\",\"ha_url\":\"ha.local:8123\","
                                "\"ha_token\":\"" TOKEN "\",\"ha_outdoor_entity\":\"sensor.porch\"}",
                            err, sizeof err));

    /* The page's copy never carries the token. */
    char * pub = config_to_json(&c, false);
    CHECK(pub != NULL && strstr(pub, TOKEN) == NULL && strstr(pub, "\"ha_token_set\":\ttrue") != NULL);
    config_json_free(pub);

    /* The stored copy does, and loads back to the same settings. */
    char * saved = config_to_json(&c, true);
    CHECK(saved != NULL && strstr(saved, TOKEN) != NULL);
    config_set_defaults(&loaded);
    CHECK(config_apply_json(&loaded, saved, err, sizeof err));
    CHECK(memcmp(&c, &loaded, sizeof c) == 0);
    config_json_free(saved);
}

int main(void)
{
    test_defaults();
    test_manual_location();
    test_rejects_bad_values_unchanged();
    test_home_assistant();
    test_json_round_trip();

    if(failures == 0) {
        printf("All config tests passed.\n");
        return 0;
    }
    printf("%d check(s) failed.\n", failures);
    return 1;
}
