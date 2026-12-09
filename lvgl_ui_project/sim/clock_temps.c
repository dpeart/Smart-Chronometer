/**
 * @file clock_temps.c
 */

#include "clock_temps.h"

#include <stdio.h>
#include <string.h>

#include "lvgl.h"
#include UI_HEADER

static bool forecast_valid;
static double forecast_f;
static bool ha_outdoor_valid;
static double ha_outdoor_f;
static bool indoor_configured;
static bool indoor_valid;
static double indoor_f;

static int round_to_int(double value)
{
    return (int)(value >= 0 ? value + 0.5 : value - 0.5);
}

/* Subjects notify their widgets on every set, so only changed text is written. */
static void set_if_changed(lv_subject_t * subject, const char * text)
{
    const char * old = lv_subject_get_string(subject);
    if(old == NULL || strcmp(old, text) != 0) lv_subject_set_string(subject, text);
}

static void render(void)
{
    char buf[32];

    if(ha_outdoor_valid || forecast_valid) {
        snprintf(buf, sizeof buf, "%d°", round_to_int(ha_outdoor_valid ? ha_outdoor_f : forecast_f));
        set_if_changed(subject_clock_weather_temperature, buf);
    }

    if(indoor_configured) {
        /* The house mark beside it says "indoor", so the text is just the number. */
        if(indoor_valid) snprintf(buf, sizeof buf, "%d°", round_to_int(indoor_f));
        else snprintf(buf, sizeof buf, "--°");
        set_if_changed(subject_clock_indoor_temperature, buf);
    }

    int visible = indoor_configured ? 1 : 0;
    if(lv_subject_get_int(subject_clock_indoor_visible) != visible) {
        lv_subject_set_int(subject_clock_indoor_visible, visible);
    }
}

void clock_temps_set_forecast_outdoor(double temp_f)
{
    forecast_valid = true;
    forecast_f = temp_f;
    render();
}

void clock_temps_set_ha_outdoor(bool valid, double temp_f)
{
    ha_outdoor_valid = valid;
    ha_outdoor_f = temp_f;
    render();
}

void clock_temps_set_ha_indoor(bool configured, bool valid, double temp_f)
{
    indoor_configured = configured;
    indoor_valid = valid;
    indoor_f = temp_f;
    render();
}
