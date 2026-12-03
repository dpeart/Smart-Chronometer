/**
 * @file weather.h
 *
 * Platform-independent weather logic. The caller fetches the Open-Meteo JSON
 * (no API key) and passes the text here. Nothing in this module uses sockets
 * or LVGL.
 */

#ifndef WEATHER_H
#define WEATHER_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stddef.h>

#define WEATHER_FORECAST_DAYS 4

typedef struct {
    char time[20];          /* local ISO time, e.g. "2026-12-03T16:00" */
    double temperature_f;
    double apparent_f;
    int humidity_pct;
    double wind_mph;
    int weather_code;       /* WMO code */
} weather_current_t;

#define WEATHER_PRECIP_BINS 24   /* one bin per hour of the day */

typedef struct {
    char date[11];          /* "YYYY-MM-DD" */
    int weather_code;
    double high_f;
    double low_f;
    int precip_pct;         /* probability of precipitation, max for the day */
    int precip_bins[WEATHER_PRECIP_BINS];   /* max probability per two hours */
} weather_day_t;

typedef struct {
    weather_current_t current;
    weather_day_t days[WEATHER_FORECAST_DAYS];
    int day_count;
} weather_forecast_t;

/** Icons available in the UI. Map to images in the caller. */
typedef enum {
    WEATHER_ICON_CLEAR,
    WEATHER_ICON_PARTLY_CLOUDY,
    WEATHER_ICON_CLOUDY,
    WEATHER_ICON_RAIN,
    WEATHER_ICON_SNOW,
    WEATHER_ICON_STORM
} weather_icon_t;

/**
 * Write the Open-Meteo forecast URL for a location (path and query only;
 * the host is api.open-meteo.com).
 * @return length written, or 0 if the buffer is too small
 */
size_t weather_build_path(char * buf, size_t cap, double latitude, double longitude);

/**
 * Parse Open-Meteo JSON into `out`.
 * @return true when the current conditions and at least one day were read
 */
bool weather_parse_open_meteo(const char * json, weather_forecast_t * out);

/** Years of history used for the "vs average" comparison. */
#define WEATHER_HISTORY_YEARS 10

/**
 * Write the Open-Meteo archive URL path for the same calendar date over the
 * previous WEATHER_HISTORY_YEARS years (host archive-api.open-meteo.com).
 * @return length written, or 0 if the buffer is too small
 */
size_t weather_archive_path(char * buf, size_t cap, double latitude, double longitude,
                            int year, int month, int day);

/** Average high, low and mean temperature (F) for one calendar day. */
typedef struct {
    double mean_f;
    double high_f;
    double low_f;
} weather_historical_t;

/**
 * Average of the daily mean, high and low temperatures for `month`/`day`
 * across the archive reply. Missing values are skipped per series.
 * @return true when at least one day matched
 */
bool weather_parse_historical(const char * json, int month, int day, weather_historical_t * out);

/** Short description for a WMO code, e.g. "Partly Cloudy". */
const char * weather_code_description(int code);

/** Icon to show for a WMO code. */
weather_icon_t weather_icon_for_code(int code);

/**
 * Day of week for an ISO date, Monday = 0 .. Sunday = 6.
 * @return -1 if the date is not valid
 */
int weather_weekday_from_iso(const char * iso_date);

#ifdef __cplusplus
}
#endif

#endif /* WEATHER_H */
