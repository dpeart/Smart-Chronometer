/**
 * @file lvgl_ui_project.c
 */

/*********************
 *      INCLUDES
 *********************/

#include "lvgl_ui_project.h"
#include "widgets/dial_arclabel.h"

#include "lvgl/lvgl.h"
#include <errno.h>
#include <stdlib.h>

/*********************
 *      DEFINES
 *********************/

/**********************
 *      TYPEDEFS
 **********************/

/**********************
 *  STATIC PROTOTYPES
 **********************/

/**********************
 *  STATIC VARIABLES
 **********************/

/**********************
 *      MACROS
 **********************/

/**********************
 *   GLOBAL FUNCTIONS
 **********************/

#define WEATHER_CHART_POINT_COUNT 24
#define WEATHER_ICON_SUBJECT_COUNT 5

static lv_subject_t * weather_icon_subjects[WEATHER_ICON_SUBJECT_COUNT];

void weather_icon_bind_subject(lv_event_t * e)
{
    lv_obj_t * image = lv_event_get_target(e);
    const char * user_data = (const char *)lv_event_get_user_data(e);
    if(!image || !user_data) return;

    char * end = NULL;
    long index = strtol(user_data, &end, 10);
    if(end == user_data || *end != '\0' || index < 0 || index >= WEATHER_ICON_SUBJECT_COUNT) {
        LV_LOG_WARN("Invalid weather icon subject index");
        return;
    }

    lv_subject_t * subject = weather_icon_subjects[index];
    if(subject) lv_image_bind_src(image, subject);
}
void clock_moon_shadow_bind_subject(lv_event_t * e)
{
    lv_obj_t * image = lv_event_get_target(e);
    if(image && subject_clock_moon_shadow) lv_image_bind_src(image, subject_clock_moon_shadow);
}

#define WEATHER_CHART_MAX_VALUE 100

static lv_subject_t * weather_chart_subjects[] = {
    NULL,
    NULL,
    NULL,
    NULL
};

static const size_t weather_chart_subject_count = sizeof(weather_chart_subjects) / sizeof(weather_chart_subjects[0]);

static void weather_chart_update(lv_obj_t * chart, lv_subject_t * subject)
{
    const char * text = lv_subject_get_string(subject);
    int32_t values[WEATHER_CHART_POINT_COUNT] = {0};
    size_t count = 0;
    const char * cursor = text;

    while(cursor && *cursor && count < WEATHER_CHART_POINT_COUNT) {
        while(*cursor == ' ' || *cursor == '\t' || *cursor == '\r' || *cursor == '\n') cursor++;
        if(!*cursor) break;

        errno = 0;
        char * end = NULL;
        long value = strtol(cursor, &end, 10);
        if(end == cursor || errno == ERANGE || value < 0 || value > WEATHER_CHART_MAX_VALUE) {
            LV_LOG_WARN("Invalid precipitation chart data: expected 24 integers in range 0..100");
            return;
        }

        values[count++] = (int32_t)value;
        cursor = end;
    }

    while(cursor && (*cursor == ' ' || *cursor == '\t' || *cursor == '\r' || *cursor == '\n')) cursor++;
    if(count != WEATHER_CHART_POINT_COUNT || (cursor && *cursor)) {
        LV_LOG_WARN("Invalid precipitation chart data: expected exactly 24 integers");
        return;
    }

    lv_chart_series_t * series = lv_chart_get_series_next(chart, NULL);
    if(!series) {
        LV_LOG_WARN("Precipitation chart has no data series");
        return;
    }

    lv_chart_set_series_values(chart, series, values, WEATHER_CHART_POINT_COUNT);
    lv_chart_refresh(chart);
}

static void weather_chart_subject_changed(lv_observer_t * observer, lv_subject_t * subject)
{
    lv_obj_t * chart = lv_observer_get_target_obj(observer);
    if(chart && lv_obj_is_valid(chart)) weather_chart_update(chart, subject);
}

void weather_chart_bind_subject(lv_event_t * e)
{
    lv_obj_t * chart = lv_event_get_target(e);
    if(!chart) return;

    char * end = NULL;
    long index = strtol((const char *)lv_event_get_user_data(e), &end, 10);
    if(end == (const char *)lv_event_get_user_data(e) || *end != '\0' || index < 0 || (size_t)index >= weather_chart_subject_count) {
        LV_LOG_WARN("Invalid precipitation chart subject index");
        return;
    }

    lv_subject_t * subject = weather_chart_subjects[index];
    if(subject) {
        lv_subject_add_observer_obj(subject, weather_chart_subject_changed, chart, NULL);
        weather_chart_update(chart, subject);
    }
}

void lvgl_ui_project_init(const char * asset_path)
{
    LV_LOG("Initializing custom C code using LVGL v%d.%d.%d", LVGL_VERSION_MAJOR, LVGL_VERSION_MINOR, LVGL_VERSION_PATCH);

    dial_arclabel_register();
    lvgl_ui_project_init_gen(asset_path);

    weather_chart_subjects[0] = subject_weather_chart_values_0;
    weather_chart_subjects[1] = subject_weather_chart_values_1;
    weather_chart_subjects[2] = subject_weather_chart_values_2;
    weather_chart_subjects[3] = subject_weather_chart_values_3;

    weather_icon_subjects[0] = subject_weather_current_icon;
    weather_icon_subjects[1] = subject_weather_icon_0;
    weather_icon_subjects[2] = subject_weather_icon_1;
    weather_icon_subjects[3] = subject_weather_icon_2;
    weather_icon_subjects[4] = subject_weather_icon_3;
}

/**********************
 *   STATIC FUNCTIONS
 **********************/