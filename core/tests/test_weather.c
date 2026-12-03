/**
 * @file test_weather.c
 *
 * Host tests for core/weather.c. Needs cJSON sources on the include path.
 */

#include <stdio.h>
#include <string.h>

#include "weather.h"

static int failures = 0;

#define CHECK(cond) do { \
    if(!(cond)) { \
        printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        failures++; \
    } \
} while(0)

/* Captured from api.open-meteo.com for Goshen, VA (2026-12-03). */
static const char * fixture =
    "{\"latitude\":37.99234,\"longitude\":-79.41902,\"timezone\":\"America/New_York\","
    "\"current\":{\"time\":\"2026-12-03T16:00\",\"interval\":900,\"temperature_2m\":59.6,"
    "\"relative_humidity_2m\":48,\"apparent_temperature\":56.0,\"weather_code\":0,\"wind_speed_10m\":2.6},"
    "\"daily\":{\"time\":[\"2026-12-03\",\"2026-12-04\",\"2026-12-05\",\"2026-12-06\"],"
    "\"weather_code\":[3,53,3,81],\"temperature_2m_max\":[63.1,60.1,66.5,53.1],"
    "\"temperature_2m_min\":[37.9,47.3,52.3,47.8],\"precipitation_probability_max\":[0,41,69,100]}}";

static void test_parse_fixture(void)
{
    weather_forecast_t f;
    CHECK(weather_parse_open_meteo(fixture, &f));
    CHECK(f.current.temperature_f > 59.5 && f.current.temperature_f < 59.7);
    CHECK(f.current.humidity_pct == 48);
    CHECK(f.current.weather_code == 0);
    CHECK(strcmp(f.current.time, "2026-12-03T16:00") == 0);

    CHECK(f.day_count == 4);
    CHECK(strcmp(f.days[1].date, "2026-12-04") == 0);
    CHECK(f.days[1].weather_code == 53);
    CHECK(f.days[3].precip_pct == 100);
    CHECK(f.days[0].high_f > 63.0 && f.days[0].high_f < 63.2);
}

static void test_precip_bins(void)
{
    static const char * json =
        "{\"current\":{\"time\":\"2026-12-03T16:00\",\"temperature_2m\":59.6,"
        "\"relative_humidity_2m\":48,\"apparent_temperature\":56.0,\"weather_code\":0,\"wind_speed_10m\":2.6},"
        "\"daily\":{\"time\":[\"2026-12-03\"],\"weather_code\":[3],\"temperature_2m_max\":[63.1],"
        "\"temperature_2m_min\":[37.9],\"precipitation_probability_max\":[100]},"
        "\"hourly\":{\"time\":[\"2026-12-03T00:00\",\"2026-12-03T01:00\",\"2026-12-03T02:00\","
        "\"2026-12-03T23:00\",\"2026-12-04T00:00\"],"
        "\"precipitation_probability\":[10,30,5,100,90]}}";

    weather_forecast_t f;
    CHECK(weather_parse_open_meteo(json, &f));
    CHECK(f.days[0].precip_bins[0] == 10);     /* 00:00 */
    CHECK(f.days[0].precip_bins[1] == 30);     /* 01:00 */
    CHECK(f.days[0].precip_bins[2] == 5);      /* 02:00 */
    CHECK(f.days[0].precip_bins[23] == 100);   /* 23:00; next day's 00:00 ignored */
    CHECK(f.days[0].precip_bins[5] == 0);
}

static void test_parse_rejects_bad_input(void)
{
    weather_forecast_t f;
    CHECK(!weather_parse_open_meteo("not json", &f));
    CHECK(!weather_parse_open_meteo("{\"current\":{}}", &f));
}

static void test_codes_and_icons(void)
{
    CHECK(weather_icon_for_code(0) == WEATHER_ICON_CLEAR);
    CHECK(weather_icon_for_code(2) == WEATHER_ICON_PARTLY_CLOUDY);
    CHECK(weather_icon_for_code(3) == WEATHER_ICON_CLOUDY);
    CHECK(weather_icon_for_code(61) == WEATHER_ICON_RAIN);
    CHECK(weather_icon_for_code(81) == WEATHER_ICON_RAIN);
    CHECK(weather_icon_for_code(73) == WEATHER_ICON_SNOW);
    CHECK(weather_icon_for_code(95) == WEATHER_ICON_STORM);
    CHECK(strcmp(weather_code_description(3), "Overcast") == 0);
}

static void test_weekday(void)
{
    CHECK(weather_weekday_from_iso("2026-12-03") == 3);  /* Thursday */
    CHECK(weather_weekday_from_iso("2026-01-01") == 3);  /* Thursday */
    CHECK(weather_weekday_from_iso("2026-12-06") == 6);  /* Sunday */
    CHECK(weather_weekday_from_iso("bad") == -1);
}

static void test_historical_mean(void)
{
    static const char * archive =
        "{\"daily\":{\"time\":[\"2016-12-03\",\"2017-12-03\",\"2018-12-03\",\"2018-12-04\",\"2019-12-03\"],"
        "\"temperature_2m_mean\":[40.0,50.0,null,99.0,45.0],"
        "\"temperature_2m_max\":[50.0,60.0,70.0,99.0,40.0],"
        "\"temperature_2m_min\":[30.0,null,20.0,99.0,30.0]}}";

    weather_historical_t h;
    CHECK(weather_parse_historical(archive, 12, 3, &h));
    CHECK(h.mean_f > 44.99 && h.mean_f < 45.01);   /* (40 + 50 + 45) / 3 */
    CHECK(h.high_f > 54.99 && h.high_f < 55.01);   /* (50 + 60 + 70 + 40) / 4 */
    CHECK(h.low_f > 26.66 && h.low_f < 26.67);     /* (30 + 20 + 30) / 3, null skipped */
    CHECK(!weather_parse_historical(archive, 7, 4, &h));
}

static void test_archive_path(void)
{
    char path[512];
    CHECK(weather_archive_path(path, sizeof path, 37.9878, -79.4773, 2026, 12, 3) > 0);
    CHECK(strstr(path, "start_date=2016-12-03") != NULL);
    CHECK(strstr(path, "end_date=2025-12-03") != NULL);
}

static void test_build_path(void)
{
    char path[512];
    CHECK(weather_build_path(path, sizeof path, 37.9878, -79.4773) > 0);
    CHECK(strstr(path, "latitude=37.9878") != NULL);
    CHECK(strstr(path, "longitude=-79.4773") != NULL);
    CHECK(strstr(path, "forecast_days=4") != NULL);
    CHECK(weather_build_path(path, 10, 37.9878, -79.4773) == 0);  /* too small */
}

int main(void)
{
    test_parse_fixture();
    test_precip_bins();
    test_parse_rejects_bad_input();
    test_codes_and_icons();
    test_weekday();
    test_build_path();
    test_historical_mean();
    test_archive_path();

    if(failures == 0) {
        printf("All weather tests passed.\n");
        return 0;
    }
    printf("%d check(s) failed.\n", failures);
    return 1;
}
