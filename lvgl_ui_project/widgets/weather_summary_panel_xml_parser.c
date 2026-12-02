#include "weather_summary_panel.h"
#include "lvgl/lvgl.h"
#include "lv_xml/lv_xml_widget.h"
#include "lv_xml_private/lv_xml_parser.h"
#include "lv_xml_private/parsers/lv_xml_obj_parser.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static int32_t parse_int_value(const char * value, int32_t fallback)
{
    if(value == NULL || *value == '\0') return fallback;
    char * end = NULL;
    long n = strtol(value, &end, 10);
    if(end == value || *end != '\0') return fallback;
    if(n > INT32_MAX) return INT32_MAX;
    if(n < INT32_MIN) return INT32_MIN;
    return (int32_t)n;
}

static lv_color_t parse_color_value(const char * value, lv_color_t fallback)
{
    if(value == NULL || *value == '\0') return fallback;
    char * end = NULL;
    unsigned long n = strtoul(value, &end, 0);
    if(end == value || *end != '\0') return fallback;
    return lv_color_hex((uint32_t)n);
}

void * weather_summary_panel_xml_create(lv_xml_parser_state_t * state,
                                        const char ** attrs)
{
    LV_UNUSED(attrs);
    return weather_summary_panel_create((lv_obj_t *)lv_xml_state_get_parent(state));
}

void weather_summary_panel_xml_apply(lv_xml_parser_state_t * state,
                                     const char ** attrs)
{
    lv_obj_t * obj = (lv_obj_t *)lv_xml_state_get_item(state);
    lv_xml_obj_apply(state, attrs);
    if(obj == NULL || attrs == NULL) return;

    for(uint32_t i = 0; attrs[i] != NULL; i += 2) {
        const char * name = attrs[i];
        const char * value = attrs[i + 1];
        if(value == NULL) break;

        if(strcmp(name, "fill_color") == 0)
            weather_summary_panel_set_fill_color(obj, parse_color_value(value, lv_color_hex(0xF4EEE2)));
        else if(strcmp(name, "outline_color") == 0)
            weather_summary_panel_set_outline_color(obj, parse_color_value(value, lv_color_hex(0xC9BEA7)));
        else if(strcmp(name, "top_y") == 0)
            weather_summary_panel_set_top_y(obj, parse_int_value(value, 350));
        else if(strcmp(name, "bottom_y") == 0)
            weather_summary_panel_set_bottom_y(obj, parse_int_value(value, 430));
        else if(strcmp(name, "outline_width") == 0)
            weather_summary_panel_set_outline_width(obj, parse_int_value(value, 2));
    }
}

void weather_summary_panel_register(void)
{
    lv_xml_register_widget("weather_summary_panel",
                           weather_summary_panel_xml_create,
                           weather_summary_panel_xml_apply);
}
