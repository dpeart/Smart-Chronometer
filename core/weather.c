/**
 * @file weather.c
 */

#include "weather.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cJSON.h"

#define ARCHIVE_PATH_FORMAT \
    "/v1/archive?latitude=%.4f&longitude=%.4f" \
    "&start_date=%04d-%02d-%02d&end_date=%04d-%02d-%02d" \
    "&daily=temperature_2m_mean,temperature_2m_max,temperature_2m_min&temperature_unit=fahrenheit&timezone=auto"

#define FORECAST_PATH_FORMAT \
    "/v1/forecast?latitude=%.4f&longitude=%.4f" \
    "&current=temperature_2m,relative_humidity_2m,apparent_temperature,weather_code,wind_speed_10m" \
    "&daily=weather_code,temperature_2m_max,temperature_2m_min,precipitation_probability_max" \
    "&hourly=precipitation_probability" \
    "&temperature_unit=fahrenheit&wind_speed_unit=mph&timezone=auto&forecast_days=%d"

/* Hourly times are matched by their date prefix rather than by index, because
 * the forecast starts at local midnight and the days line up with the calendar. */
/* Fill the day's hourly precipitation bins from the hourly entries whose
 * time begins with the day's date ("YYYY-MM-DDTHH:MM"). */
static void fill_precip_bins(const cJSON * hourly_times, const cJSON * hourly_precip,
                             weather_day_t * day)
{
    memset(day->precip_bins, 0, sizeof day->precip_bins);
    if(!cJSON_IsArray(hourly_times) || !cJSON_IsArray(hourly_precip)) return;

    int count = cJSON_GetArraySize(hourly_times);
    int values = cJSON_GetArraySize(hourly_precip);
    if(values < count) count = values;

    size_t date_len = strlen(day->date);
    for(int i = 0; i < count; i++) {
        const char * time = cJSON_GetStringValue(cJSON_GetArrayItem(hourly_times, i));
        const cJSON * pct = cJSON_GetArrayItem(hourly_precip, i);
        if(!time || !cJSON_IsNumber(pct) || strncmp(time, day->date, date_len) != 0) continue;

        if(time[date_len] != 'T') continue;
        char * end = NULL;
        long hour = strtol(time + date_len + 1, &end, 10);
        if(end != time + date_len + 3 || hour < 0 || hour > 23) continue;

        int bin = (int)hour;
        int value = pct->valueint;
        if(value > day->precip_bins[bin]) day->precip_bins[bin] = value;
    }
}

static bool get_number(const cJSON * obj, const char * name, double * out)
{
    const cJSON * item = cJSON_GetObjectItemCaseSensitive(obj, name);
    if(!cJSON_IsNumber(item)) return false;
    *out = item->valuedouble;
    return true;
}

static bool get_string(const cJSON * obj, const char * name, char * out, size_t cap)
{
    const cJSON * item = cJSON_GetObjectItemCaseSensitive(obj, name);
    const char * text = cJSON_GetStringValue(item);
    if(!text) return false;
    snprintf(out, cap, "%s", text);
    return true;
}

size_t weather_build_path(char * buf, size_t cap, double latitude, double longitude)
{
    int n = snprintf(buf, cap, FORECAST_PATH_FORMAT, latitude, longitude, WEATHER_FORECAST_DAYS);
    if(n < 0 || (size_t)n >= cap) return 0;
    return (size_t)n;
}

size_t weather_archive_path(char * buf, size_t cap, double latitude, double longitude,
                            int year, int month, int day)
{
    int n = snprintf(buf, cap, ARCHIVE_PATH_FORMAT, latitude, longitude,
                     year - WEATHER_HISTORY_YEARS, month, day, year - 1, month, day);
    if(n < 0 || (size_t)n >= cap) return 0;
    return (size_t)n;
}

/* Averages are per series: a missing high or low for one year does not drop
 * the whole day from the average. */
bool weather_parse_historical(const char * json, int month, int day, weather_historical_t * out)
{
    cJSON * root = cJSON_Parse(json);
    if(root == NULL) return false;

    bool ok = false;
    const cJSON * daily = cJSON_GetObjectItemCaseSensitive(root, "daily");
    const cJSON * times = cJSON_GetObjectItemCaseSensitive(daily, "time");
    const cJSON * means = cJSON_GetObjectItemCaseSensitive(daily, "temperature_2m_mean");
    const cJSON * highs = cJSON_GetObjectItemCaseSensitive(daily, "temperature_2m_max");
    const cJSON * lows = cJSON_GetObjectItemCaseSensitive(daily, "temperature_2m_min");
    if(!cJSON_IsArray(times) || !cJSON_IsArray(means) ||
       !cJSON_IsArray(highs) || !cJSON_IsArray(lows)) goto done;

    char wanted[6];
    snprintf(wanted, sizeof wanted, "%02d-%02d", month, day);

    double sum[3] = { 0.0, 0.0, 0.0 };
    int count[3] = { 0, 0, 0 };
    const cJSON * series[3] = { means, highs, lows };
    int n = cJSON_GetArraySize(times);

    for(int i = 0; i < n; i++) {
        const char * date = cJSON_GetStringValue(cJSON_GetArrayItem(times, i));
        /* "YYYY-MM-DD": the month and day start at offset 5. */
        if(!date || strlen(date) < 10 || strncmp(date + 5, wanted, 5) != 0) continue;

        for(int s = 0; s < 3; s++) {
            const cJSON * value = cJSON_GetArrayItem(series[s], i);
            if(!cJSON_IsNumber(value)) continue;
            sum[s] += value->valuedouble;
            count[s]++;
        }
    }

    if(count[0] > 0 || count[1] > 0 || count[2] > 0) {
        out->mean_f = count[0] ? sum[0] / count[0] : 0.0;
        out->high_f = count[1] ? sum[1] / count[1] : 0.0;
        out->low_f = count[2] ? sum[2] / count[2] : 0.0;
        ok = true;
    }

done:
    cJSON_Delete(root);
    return ok;
}
/* Missing or malformed fields fail the whole parse, so the display keeps the
 * previous forecast instead of showing half-updated values. */
bool weather_parse_open_meteo(const char * json, weather_forecast_t * out)
{
    memset(out, 0, sizeof *out);

    cJSON * root = cJSON_Parse(json);
    if(root == NULL) return false;

    bool ok = false;
    const cJSON * cur = cJSON_GetObjectItemCaseSensitive(root, "current");
    const cJSON * daily = cJSON_GetObjectItemCaseSensitive(root, "daily");
    if(!cJSON_IsObject(cur) || !cJSON_IsObject(daily)) goto done;

    double value = 0;
    weather_current_t * c = &out->current;
    if(!get_string(cur, "time", c->time, sizeof c->time)) goto done;
    if(!get_number(cur, "temperature_2m", &c->temperature_f)) goto done;
    if(!get_number(cur, "apparent_temperature", &c->apparent_f)) goto done;
    if(!get_number(cur, "relative_humidity_2m", &value)) goto done;
    c->humidity_pct = (int)value;
    if(!get_number(cur, "wind_speed_10m", &c->wind_mph)) goto done;
    if(!get_number(cur, "weather_code", &value)) goto done;
    c->weather_code = (int)value;

    const cJSON * times = cJSON_GetObjectItemCaseSensitive(daily, "time");
    const cJSON * codes = cJSON_GetObjectItemCaseSensitive(daily, "weather_code");
    const cJSON * highs = cJSON_GetObjectItemCaseSensitive(daily, "temperature_2m_max");
    const cJSON * lows = cJSON_GetObjectItemCaseSensitive(daily, "temperature_2m_min");
    const cJSON * precip = cJSON_GetObjectItemCaseSensitive(daily, "precipitation_probability_max");
    if(!cJSON_IsArray(times) || !cJSON_IsArray(codes) || !cJSON_IsArray(highs) ||
       !cJSON_IsArray(lows) || !cJSON_IsArray(precip)) goto done;

    int count = cJSON_GetArraySize(times);
    if(count > WEATHER_FORECAST_DAYS) count = WEATHER_FORECAST_DAYS;
    if(cJSON_GetArraySize(codes) < count || cJSON_GetArraySize(highs) < count ||
       cJSON_GetArraySize(lows) < count || cJSON_GetArraySize(precip) < count) goto done;

    for(int i = 0; i < count; i++) {
        weather_day_t * d = &out->days[i];
        const char * date = cJSON_GetStringValue(cJSON_GetArrayItem(times, i));
        const cJSON * code = cJSON_GetArrayItem(codes, i);
        const cJSON * high = cJSON_GetArrayItem(highs, i);
        const cJSON * low = cJSON_GetArrayItem(lows, i);
        const cJSON * pct = cJSON_GetArrayItem(precip, i);
        if(!date || !cJSON_IsNumber(code) || !cJSON_IsNumber(high) ||
           !cJSON_IsNumber(low) || !cJSON_IsNumber(pct)) goto done;

        snprintf(d->date, sizeof d->date, "%s", date);
        d->weather_code = code->valueint;
        d->high_f = high->valuedouble;
        d->low_f = low->valuedouble;
        d->precip_pct = pct->valueint;
    }

    /* Hourly data is optional: without it the charts simply stay empty. */
    const cJSON * hourly = cJSON_GetObjectItemCaseSensitive(root, "hourly");
    if(cJSON_IsObject(hourly)) {
        const cJSON * hourly_times = cJSON_GetObjectItemCaseSensitive(hourly, "time");
        const cJSON * hourly_precip = cJSON_GetObjectItemCaseSensitive(hourly, "precipitation_probability");
        for(int i = 0; i < count; i++) {
            fill_precip_bins(hourly_times, hourly_precip, &out->days[i]);
        }
    }

    out->day_count = count;
    ok = count > 0;

done:
    cJSON_Delete(root);
    return ok;
}

const char * weather_code_description(int code)
{
    switch(code) {
        case 0:  return "Clear";
        case 1:  return "Mostly Clear";
        case 2:  return "Partly Cloudy";
        case 3:  return "Overcast";
        case 45:
        case 48: return "Fog";
        case 51:
        case 53:
        case 55: return "Drizzle";
        case 56:
        case 57: return "Freezing Drizzle";
        case 61:
        case 63:
        case 65: return "Rain";
        case 66:
        case 67: return "Freezing Rain";
        case 71:
        case 73:
        case 75: return "Snow";
        case 77: return "Snow Grains";
        case 80:
        case 81:
        case 82: return "Showers";
        case 85:
        case 86: return "Snow Showers";
        case 95: return "Thunderstorm";
        case 96:
        case 99: return "Thunderstorm, Hail";
        default: return "Unknown";
    }
}

weather_icon_t weather_icon_for_code(int code)
{
    if(code == 0 || code == 1) return WEATHER_ICON_CLEAR;
    if(code == 2) return WEATHER_ICON_PARTLY_CLOUDY;
    if(code == 3 || code == 45 || code == 48) return WEATHER_ICON_CLOUDY;
    if(code >= 51 && code <= 67) return WEATHER_ICON_RAIN;
    if(code >= 80 && code <= 82) return WEATHER_ICON_RAIN;
    if(code >= 71 && code <= 77) return WEATHER_ICON_SNOW;
    if(code == 85 || code == 86) return WEATHER_ICON_SNOW;
    if(code >= 95) return WEATHER_ICON_STORM;
    return WEATHER_ICON_CLOUDY;
}

/* Parsed by hand from the date text, so no time zone or locale can shift the
 * day: "2026-12-03" is always Thursday. */
int weather_weekday_from_iso(const char * iso_date)
{
    /* Expect exactly "YYYY-MM-DD". */
    if(strlen(iso_date) != 10 || iso_date[4] != '-' || iso_date[7] != '-') return -1;

    char * end = NULL;
    long y = strtol(iso_date, &end, 10);
    if(end != iso_date + 4) return -1;
    long m = strtol(iso_date + 5, &end, 10);
    if(end != iso_date + 7) return -1;
    long d = strtol(iso_date + 8, &end, 10);
    if(end != iso_date + 10) return -1;
    if(m < 1 || m > 12 || d < 1 || d > 31) return -1;

    /* Sakamoto's method: 0 = Sunday. */
    static const int offset[] = { 0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4 };
    if(m < 3) y -= 1;
    long sunday_based = (y + y / 4 - y / 100 + y / 400 + offset[m - 1] + d) % 7;
    return (int)((sunday_based + 6) % 7);
}
