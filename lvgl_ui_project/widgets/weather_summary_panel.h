#ifndef WEATHER_SUMMARY_PANEL_H
#define WEATHER_SUMMARY_PANEL_H
#include "lvgl/lvgl.h"
#ifdef __cplusplus
extern "C" {
#endif
lv_obj_t * weather_summary_panel_create(lv_obj_t * parent);
void weather_summary_panel_set_fill_color(lv_obj_t * obj, lv_color_t color);
void weather_summary_panel_set_outline_color(lv_obj_t * obj, lv_color_t color);
void weather_summary_panel_set_top_y(lv_obj_t * obj, int32_t top_y);
void weather_summary_panel_set_bottom_y(lv_obj_t * obj, int32_t bottom_y);
void weather_summary_panel_set_outline_width(lv_obj_t * obj, int32_t width);
void weather_summary_panel_register(void);
#ifdef __cplusplus
}
#endif
#endif
