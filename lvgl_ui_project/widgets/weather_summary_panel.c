#include "weather_summary_panel.h"
#include <math.h>
#include <stdint.h>

#define WSP_SIZE 480.0
#define WSP_CENTER 240.0
#define WSP_RADIUS 240.0
#define WSP_DEFAULT_TOP_Y 350
#define WSP_DEFAULT_BOTTOM_Y 430
#define WSP_DEFAULT_LINE_W 2
#define WSP_SEGMENTS 64

typedef struct {
    lv_color_t fill_color;
    lv_color_t outline_color;
    int32_t top_y;
    int32_t bottom_y;
    int32_t outline_width;
} weather_summary_panel_data_t;

static weather_summary_panel_data_t * get_data(lv_obj_t * obj)
{
    return (weather_summary_panel_data_t *)lv_obj_get_user_data(obj);
}

static double half_width_at_y(double y)
{
    double dy = y - WSP_CENTER;
    double v = WSP_RADIUS * WSP_RADIUS - dy * dy;
    return sqrt(v > 0.0 ? v : 0.0);
}

static lv_point_precise_t make_point(lv_point_precise_t center, double scale,
                                     double x, double y)
{
    lv_point_precise_t p;
    p.x = (lv_coord_t)lround(center.x + (x - WSP_CENTER) * scale);
    p.y = (lv_coord_t)lround(center.y + (y - WSP_CENTER) * scale);
    return p;
}

static void draw_triangle(lv_layer_t * layer, lv_point_precise_t a,
                          lv_point_precise_t b, lv_point_precise_t c,
                          lv_color_t color)
{
    lv_draw_triangle_dsc_t dsc;
    lv_draw_triangle_dsc_init(&dsc);
    dsc.p[0] = a;
    dsc.p[1] = b;
    dsc.p[2] = c;
    dsc.color = color;
    dsc.opa = LV_OPA_COVER;
    lv_draw_triangle(layer, &dsc);
}

static void draw_line(lv_layer_t * layer, lv_point_precise_t a,
                      lv_point_precise_t b, lv_color_t color, int32_t width)
{
    lv_draw_line_dsc_t dsc;
    lv_draw_line_dsc_init(&dsc);
    dsc.p1 = a;
    dsc.p2 = b;
    dsc.color = color;
    dsc.width = width > 0 ? width : 1;
    dsc.opa = LV_OPA_COVER;
    dsc.round_start = 1;
    dsc.round_end = 1;
    lv_draw_line(layer, &dsc);
}

static void draw_panel(lv_event_t * e)
{
    lv_obj_t * obj = lv_event_get_target(e);
    weather_summary_panel_data_t * data = get_data(obj);
    lv_layer_t * layer = lv_event_get_layer(e);
    if(data == NULL || layer == NULL) return;

    /* This lower-panel geometry requires a longer top chord than bottom chord. */
    if(data->top_y <= 240 || data->bottom_y <= data->top_y ||
       data->bottom_y >= 480) return;

    double top_half = half_width_at_y(data->top_y);
    double bottom_half = half_width_at_y(data->bottom_y);
    if(bottom_half >= top_half || bottom_half <= 0.0) return;

    lv_area_t coords;
    lv_obj_get_coords(obj, &coords);
    int32_t width = lv_area_get_width(&coords);
    int32_t height = lv_area_get_height(&coords);
    if(width <= 0 || height <= 0) return;

    /* Uniform scaling keeps both sides on the same circular perimeter. */
    double scale = (double)(width < height ? width : height) / WSP_SIZE;
    lv_point_precise_t center = {
        .x = (lv_coord_t)(coords.x1 + width / 2),
        .y = (lv_coord_t)(coords.y1 + height / 2)
    };

    /* Fill the curved-sided panel using horizontal tessellated strips. */
    double prev_y = data->top_y;
    double prev_half = top_half;
    for(int32_t i = 1; i <= WSP_SEGMENTS; i++) {
        double t = (double)i / WSP_SEGMENTS;
        double y = data->top_y + (data->bottom_y - data->top_y) * t;
        double half = half_width_at_y(y);

        lv_point_precise_t tl = make_point(center, scale, WSP_CENTER - prev_half, prev_y);
        lv_point_precise_t tr = make_point(center, scale, WSP_CENTER + prev_half, prev_y);
        lv_point_precise_t bl = make_point(center, scale, WSP_CENTER - half, y);
        lv_point_precise_t br = make_point(center, scale, WSP_CENTER + half, y);

        draw_triangle(layer, tl, tr, br, data->fill_color);
        draw_triangle(layer, tl, br, bl, data->fill_color);
        prev_y = y;
        prev_half = half;
    }

    if(data->outline_width > 0) {
        int32_t line_w = (int32_t)lround(data->outline_width * scale);
        if(line_w < 1) line_w = 1;

        lv_point_precise_t top_left = make_point(center, scale, WSP_CENTER-top_half, data->top_y);
        lv_point_precise_t top_right = make_point(center, scale, WSP_CENTER+top_half, data->top_y);
        lv_point_precise_t bottom_left = make_point(center, scale, WSP_CENTER-bottom_half, data->bottom_y);
        lv_point_precise_t bottom_right = make_point(center, scale, WSP_CENTER+bottom_half, data->bottom_y);

        draw_line(layer, top_left, top_right, data->outline_color, line_w);
        draw_line(layer, bottom_left, bottom_right, data->outline_color, line_w);

        prev_y = data->top_y;
        prev_half = top_half;
        for(int32_t i = 1; i <= WSP_SEGMENTS; i++) {
            double t = (double)i / WSP_SEGMENTS;
            double y = data->top_y + (data->bottom_y - data->top_y) * t;
            double half = half_width_at_y(y);

            lv_point_precise_t left0 = make_point(center, scale, WSP_CENTER-prev_half, prev_y);
            lv_point_precise_t left1 = make_point(center, scale, WSP_CENTER-half, y);
            lv_point_precise_t right0 = make_point(center, scale, WSP_CENTER+prev_half, prev_y);
            lv_point_precise_t right1 = make_point(center, scale, WSP_CENTER+half, y);

            draw_line(layer, left0, left1, data->outline_color, line_w);
            draw_line(layer, right0, right1, data->outline_color, line_w);
            prev_y = y;
            prev_half = half;
        }
    }
}



void weather_summary_panel_set_fill_color(lv_obj_t * obj, lv_color_t color)
{
    weather_summary_panel_data_t * d = get_data(obj);
    if(d) { d->fill_color = color; lv_obj_invalidate(obj); }
}
void weather_summary_panel_set_outline_color(lv_obj_t * obj, lv_color_t color)
{
    weather_summary_panel_data_t * d = get_data(obj);
    if(d) { d->outline_color = color; lv_obj_invalidate(obj); }
}
void weather_summary_panel_set_top_y(lv_obj_t * obj, int32_t value)
{
    weather_summary_panel_data_t * d = get_data(obj);
    if(d) { d->top_y = value; lv_obj_invalidate(obj); }
}
void weather_summary_panel_set_bottom_y(lv_obj_t * obj, int32_t value)
{
    weather_summary_panel_data_t * d = get_data(obj);
    if(d) { d->bottom_y = value; lv_obj_invalidate(obj); }
}
void weather_summary_panel_set_outline_width(lv_obj_t * obj, int32_t value)
{
    weather_summary_panel_data_t * d = get_data(obj);
    if(d) { d->outline_width = value; lv_obj_invalidate(obj); }
}


/*
 * LVGL Pro generated-class hooks.
 *
 * Object creation is implemented by weather_summary_panel_gen.c.
 * These hooks provide this widget's private state, drawing, and cleanup.
 */
void weather_summary_panel_constructor_hook(lv_obj_t * obj)
{
    weather_summary_panel_data_t * data = lv_malloc(sizeof(*data));
    if(data == NULL) {
        LV_LOG_ERROR("weather_summary_panel: unable to allocate widget data");
        return;
    }

    data->fill_color = lv_color_hex(0xF4EEE2);
    data->outline_color = lv_color_hex(0xC9BEA7);
    data->top_y = WSP_DEFAULT_TOP_Y;
    data->bottom_y = WSP_DEFAULT_BOTTOM_Y;
    data->outline_width = WSP_DEFAULT_LINE_W;

    lv_obj_set_user_data(obj, data);

    /* This is a passive backdrop. Do not let its full-screen bounds intercept taps. */
    lv_obj_set_clickable(obj, false);
    lv_obj_set_click_focusable(obj, false);
    lv_obj_set_scrollable(obj, false);

    /* Keep the custom-drawn widget itself visually transparent. */
    lv_obj_set_style_bg_opa(obj, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(obj, 0, 0);
    lv_obj_set_style_pad_all(obj, 0, 0);
}

void weather_summary_panel_destructor_hook(lv_obj_t * obj)
{
    weather_summary_panel_data_t * data = get_data(obj);
    if(data != NULL) {
        lv_free(data);
        lv_obj_set_user_data(obj, NULL);
    }
}

void weather_summary_panel_event_hook(lv_event_t * e)
{
    if(lv_event_get_code(e) == LV_EVENT_DRAW_MAIN) {
        draw_panel(e);
    }
}
