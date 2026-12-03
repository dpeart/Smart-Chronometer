/**
 * @file test_location.c
 *
 * Host tests for core/location.c. Needs cJSON sources on the include path.
 */

#include <stdio.h>
#include <string.h>

#include "location.h"
#include "location_config.h"

static int failures = 0;

#define CHECK(cond) do { \
    if(!(cond)) { \
        printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        failures++; \
    } \
} while(0)

/* Captured from ip-api.com/json for this PC. */
static const char * success_reply =
    "{\"status\":\"success\",\"regionName\":\"Virginia\",\"city\":\"Goshen\","
    "\"lat\":37.9846,\"lon\":-79.4937,\"timezone\":\"America/New_York\",\"query\":\"131.162.219.48\"}";

static void test_parse_success(void)
{
    location_t loc;
    location_set_default(&loc);

    CHECK(location_parse_ip_api(success_reply, &loc));
    CHECK(strcmp(loc.city, "Goshen") == 0);
    CHECK(loc.latitude > 37.98 && loc.latitude < 37.99);
    CHECK(loc.longitude < -79.49 && loc.longitude > -79.50);
    CHECK(strcmp(loc.timezone, "America/New_York") == 0);
}

static void test_failure_keeps_previous(void)
{
    static const char * fail_reply = "{\"status\":\"fail\",\"message\":\"reserved range\"}";
    location_t loc;
    location_set_default(&loc);

    CHECK(!location_parse_ip_api(fail_reply, &loc));
    CHECK(strcmp(loc.city, LOCATION_DEFAULT_CITY) == 0);   /* unchanged */
    CHECK(!location_parse_ip_api("not json", &loc));
}

static void test_default_values(void)
{
    location_t loc;
    location_set_default(&loc);
    CHECK(strcmp(loc.city, "Goshen") == 0);
    CHECK(loc.latitude > 37.98 && loc.latitude < 37.99);
}

int main(void)
{
    test_parse_success();
    test_failure_keeps_previous();
    test_default_values();

    if(failures == 0) {
        printf("All location tests passed.\n");
        return 0;
    }
    printf("%d check(s) failed.\n", failures);
    return 1;
}
