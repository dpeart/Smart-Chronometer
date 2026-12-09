/**
 * @file weather_driver.c
 */

#include <stdio.h>
#include <string.h>
#include <time.h>

#include "lvgl.h"
#include "weather_driver.h"
#include "clock_driver.h"
#include "clock_temps.h"
#include "config_store.h"
#include "http_get.h"
#include "location.h"
#include "weather.h"
#include UI_HEADER

#ifdef _WIN32
#include <windows.h>
#endif

#define WEATHER_HOST "api.open-meteo.com"
#define ARCHIVE_HOST "archive-api.open-meteo.com"
#define IP_API_HOST "ip-api.com"
#define REFRESH_MS (15 * 60 * 1000)
#define RETRY_MS (60 * 1000)
#define POLL_PERIOD_MS 500
#define JSON_BUFFER_SIZE 16384
#define ARCHIVE_BUFFER_SIZE 131072  /* ten years of daily mean, high and low (~92 KB) */

/* Filled by the worker thread; read on the LVGL thread. */
/* Location used for the requests: the default, then the IP lookup. The LVGL
 * thread reads result_location, a copy the worker publishes with each forecast. */
static location_t location;
static location_t result_location;

static volatile long historical_valid = 0;
static weather_historical_t historical;

static const char * const weekday_names[7] = {
    "MON", "TUE", "WED", "THU", "FRI", "SAT", "SUN"
};

static const void * icon_image(weather_icon_t icon)
{
    switch(icon) {
        case WEATHER_ICON_CLEAR:         return weather_clear_day;
        case WEATHER_ICON_PARTLY_CLOUDY: return weather_partly_cloudy_day;
        case WEATHER_ICON_CLOUDY:        return weather_cloudy;
        case WEATHER_ICON_RAIN:          return weather_rain_chance_high;
        case WEATHER_ICON_SNOW:          return weather_snow;
        case WEATHER_ICON_STORM:         return clock_weather_storm;
    }
    return weather_cloudy;
}

static int round_to_int(double value)
{
    return (int)(value >= 0 ? value + 0.5 : value - 0.5);
}

static void apply_forecast(const weather_forecast_t * f)
{
    char buf[64];
    const weather_current_t * c = &f->current;
    int code = c->weather_code;

    /* The clock face may show a Home Assistant sensor instead; clock_temps decides. */
    clock_temps_set_forecast_outdoor(c->temperature_f);
    snprintf(buf, sizeof buf, "%d°", round_to_int(c->temperature_f));
    lv_subject_set_string(subject_weather_current_temperature, buf);

    lv_subject_set_string(subject_weather_location, result_location.city);
    lv_subject_set_string(subject_weather_current_description, weather_code_description(code));

    snprintf(buf, sizeof buf, "Feels %d° - %d%% RH - %d mph",
             round_to_int(c->apparent_f), c->humidity_pct, round_to_int(c->wind_mph));
    lv_subject_set_string(subject_weather_current_details, buf);

    lv_subject_set_pointer(subject_weather_current_icon,
                           (void *)icon_image(weather_icon_for_code(code)));

    if(historical_valid && f->day_count > 0) {
        const weather_day_t * today = &f->days[0];
        snprintf(buf, sizeof buf, "%+d° HI / %+d° LO",
                 round_to_int(today->high_f - historical.high_f),
                 round_to_int(today->low_f - historical.low_f));
        lv_subject_set_string(subject_weather_historical_comparison, buf);
    }

    int today = weather_weekday_from_iso(f->days[0].date);
    lv_subject_set_int(subject_weather_today_weekday, today < 0 ? 0 : today);

    lv_subject_t * day_names[WEATHER_FORECAST_DAYS] = {
        subject_weather_day_name_0, subject_weather_day_name_1,
        subject_weather_day_name_2, subject_weather_day_name_3
    };
    lv_subject_t * high_lows[WEATHER_FORECAST_DAYS] = {
        subject_weather_day_high_low_0, subject_weather_day_high_low_1,
        subject_weather_day_high_low_2, subject_weather_day_high_low_3
    };
    lv_subject_t * icons[WEATHER_FORECAST_DAYS] = {
        subject_weather_icon_0, subject_weather_icon_1,
        subject_weather_icon_2, subject_weather_icon_3
    };
    lv_subject_t * summaries[WEATHER_FORECAST_DAYS] = {
        subject_weather_active_summary_0, subject_weather_active_summary_1,
        subject_weather_active_summary_2, subject_weather_active_summary_3
    };
    lv_subject_t * charts[WEATHER_FORECAST_DAYS] = {
        subject_weather_chart_values_0, subject_weather_chart_values_1,
        subject_weather_chart_values_2, subject_weather_chart_values_3
    };

    for(int i = 0; i < WEATHER_FORECAST_DAYS; i++) {
        const weather_day_t * d = &f->days[i];
        const char * name = "Today";
        int weekday = weather_weekday_from_iso(d->date);
        if(i > 0 && weekday >= 0) name = weekday_names[weekday];

        if(i >= f->day_count) {
            lv_subject_set_string(day_names[i], "--");
            lv_subject_set_string(high_lows[i], "--°/--°");
            lv_subject_set_string(charts[i], "0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0");
            continue;
        }

        /* Twenty-four space-separated hourly precipitation values, 0..100. */
        char chart[128] = "";
        size_t used = 0;
        for(int b = 0; b < WEATHER_PRECIP_BINS; b++) {
            used += (size_t)snprintf(chart + used, sizeof chart - used, b ? " %d" : "%d",
                                     d->precip_bins[b]);
        }
        lv_subject_set_string(charts[i], chart);

        lv_subject_set_string(day_names[i], name);

        snprintf(buf, sizeof buf, "%d°/%d°", round_to_int(d->high_f), round_to_int(d->low_f));
        lv_subject_set_string(high_lows[i], buf);

        lv_subject_set_pointer(icons[i], (void *)icon_image(weather_icon_for_code(d->weather_code)));

        char summary[96];
        snprintf(summary, sizeof summary, "%s: %s, %d%% rain", name,
                 weather_code_description(d->weather_code), d->precip_pct);
        lv_subject_set_string(summaries[i], summary);
    }
}

#ifdef _WIN32

static volatile LONG result_ready = 0;
static volatile LONG fetch_running = 0;
static weather_forecast_t result;
static volatile ULONGLONG next_fetch_at = 0;

/* The historical average changes once a day and the archive reply is large,
 * so it is fetched only at the first refresh of each day. */
static int archive_yday = -1;      /* reset when the location changes */

static void refresh_historical_mean(void)
{
    static char archive[ARCHIVE_BUFFER_SIZE];
    char path[512];

    time_t now = (time_t)clock_driver_now_utc();
    const struct tm * local = localtime(&now);
    if(local == NULL || local->tm_yday == archive_yday) return;

    int year = local->tm_year + 1900;
    int month = local->tm_mon + 1;
    int day = local->tm_mday;
    int yday = local->tm_yday;


    if(weather_archive_path(path, sizeof path, location.latitude, location.longitude,
                            year, month, day) > 0 &&
       http_get(ARCHIVE_HOST, path, true, archive, sizeof archive) &&
       weather_parse_historical(archive, month, day, &historical)) {

        InterlockedExchange(&historical_valid, 1);
        archive_yday = yday;
    } else {
        printf("Weather: historical average unavailable\n");
    }
}

static bool location_detected = false;

/* Network I/O happens here, off the UI thread. The worker only publishes
 * results; the LVGL timer applies them, so widgets are never touched from this
 * thread. A failed fetch retries sooner than a successful one refreshes. */
static DWORD WINAPI fetch_thread(LPVOID unused)
{
    (void)unused;
    static char json[JSON_BUFFER_SIZE];
    char path[512];
    bool ok = false;

    app_config_t cfg;
    config_store_get(&cfg);

    /* A manual location from the settings is used as is. Otherwise the location
     * is looked up once; until that succeeds the settings' location stays in use. */
    if(!cfg.location_auto || !location_detected) {
        location_set_default(&location);
        snprintf(location.city, sizeof location.city, "%s", cfg.city);
        location.latitude = cfg.latitude;
        location.longitude = cfg.longitude;
    }
    if(cfg.location_auto && !location_detected) {
        char reply[1024];
        if(http_get(IP_API_HOST, location_ip_api_path(), false, reply, sizeof reply) &&
           location_parse_ip_api(reply, &location)) {
            location_detected = true;
            printf("Location: %s (%.4f, %.4f)\n", location.city, location.latitude, location.longitude);
        } else {
            printf("Location: lookup failed, using %s from the settings\n", location.city);
        }
    }

    if(weather_build_path(path, sizeof path, location.latitude, location.longitude) > 0 &&
       http_get(WEATHER_HOST, path, true, json, sizeof json)) {
        ok = weather_parse_open_meteo(json, &result);
    }

    if(ok) refresh_historical_mean();

    if(ok) {
        result_location = location;
        InterlockedExchange(&result_ready, 1);
        next_fetch_at = GetTickCount64() + REFRESH_MS;
    } else {
        printf("Weather: fetch failed, retrying in 60 s\n");
        next_fetch_at = GetTickCount64() + RETRY_MS;
    }

    InterlockedExchange(&fetch_running, 0);
    return 0;
}

static void poll_cb(lv_timer_t * timer)
{
    LV_UNUSED(timer);

    if(InterlockedCompareExchange(&result_ready, 0, 1) == 1) {
        apply_forecast(&result);
    }

    /* A saved settings change may move the location: look it up again and
     * refetch at once. Waits for a running fetch, which uses these variables. */
    static unsigned seen_version = 0;
    unsigned version = config_store_version();
    if(!fetch_running && version != seen_version) {
        if(seen_version != 0) {
            location_detected = false;
            archive_yday = -1;
            InterlockedExchange(&historical_valid, 0);
            next_fetch_at = 0;
        }
        seen_version = version;
    }

    if(!fetch_running && GetTickCount64() >= next_fetch_at) {
        InterlockedExchange(&fetch_running, 1);
        HANDLE thread = CreateThread(NULL, 0, fetch_thread, NULL, 0, NULL);
        if(thread) CloseHandle(thread);
        else InterlockedExchange(&fetch_running, 0);
    }
}

#else

static void poll_cb(lv_timer_t * timer)
{
    LV_UNUSED(timer);   /* no HTTP client on this platform yet */
}

#endif

void weather_driver_init(void)
{
    location_set_default(&location);
    result_location = location;
    lv_timer_create(poll_cb, POLL_PERIOD_MS, NULL);
}
