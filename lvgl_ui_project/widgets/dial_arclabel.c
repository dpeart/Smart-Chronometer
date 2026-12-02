#include "dial_arclabel.h"
#include "dial_arclabel_private_gen.h"

#include "lvgl/lvgl.h"

/*
 * The widget's XML view contains exactly one named host child. The native
 * lv_arclabel is created as that host's only child. This keeps the generated
 * widget root compatible with LVGL Pro while delegating all curved-text
 * rendering and layout to LVGL's native object.
 */
static lv_obj_t * dial_arclabel_get_native(lv_obj_t * obj)
{
    if(obj == NULL) return NULL;

    dial_arclabel_t * widget = (dial_arclabel_t *)obj;
    if(widget->arc_label_host == NULL) return NULL;

    return lv_obj_get_child(widget->arc_label_host, 0);
}

void dial_arclabel_constructor_hook(lv_obj_t * obj)
{
    dial_arclabel_t * widget = (dial_arclabel_t *)obj;
    if(widget->arc_label_host == NULL) return;

    lv_obj_t * native = lv_arclabel_create(widget->arc_label_host);
    if(native == NULL) return;

    /* The native object fills the host; LVGL computes glyph positions. */
    lv_obj_set_size(native, LV_PCT(100), LV_PCT(100));
    lv_obj_center(native);
    lv_obj_set_style_bg_opa(native, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_border_width(native, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(native, 0, LV_PART_MAIN);

    /* Explicit adapter defaults; XML/API values can override these later. */
    lv_arclabel_set_text(native, "Arced Text");
    lv_arclabel_set_radius(native, 175);
    lv_arclabel_set_angle_start(native, 0);
    lv_arclabel_set_angle_size(native, 360);
    lv_arclabel_set_dir(native, LV_ARCLABEL_DIR_CLOCKWISE);
    lv_arclabel_set_text_horizontal_align(native, LV_ARCLABEL_TEXT_ALIGN_CENTER);
    lv_arclabel_set_center_offset_x(native, 0);
    lv_arclabel_set_center_offset_y(native, 0);
}

void dial_arclabel_destructor_hook(lv_obj_t * obj)
{
    /* The native arc label is a child of arc_label_host and is deleted
     * automatically with the widget. No separately allocated state exists. */
    LV_UNUSED(obj);
}

void dial_arclabel_event_hook(lv_event_t * e)
{
    /* No custom event behavior is required. Native drawing remains in LVGL. */
    LV_UNUSED(e);
}

void dial_arclabel_set_text(lv_obj_t * obj, const char * text)
{
    lv_obj_t * native = dial_arclabel_get_native(obj);
    if(native != NULL) lv_arclabel_set_text(native, text);
}

void dial_arclabel_set_radius(lv_obj_t * obj, int32_t radius)
{
    lv_obj_t * native = dial_arclabel_get_native(obj);
    if(native == NULL) return;

    lv_arclabel_set_radius(native, radius < 0 ? 0U : (uint32_t)radius);
}

void dial_arclabel_set_start_angle(lv_obj_t * obj, int32_t start_angle)
{
    lv_obj_t * native = dial_arclabel_get_native(obj);
    if(native != NULL) lv_arclabel_set_angle_start(native, (lv_value_precise_t)start_angle);
}

void dial_arclabel_set_angle_span(lv_obj_t * obj, int32_t angle_span)
{
    lv_obj_t * native = dial_arclabel_get_native(obj);
    if(native != NULL) lv_arclabel_set_angle_size(native, (lv_value_precise_t)angle_span);
}

void dial_arclabel_set_dir(lv_obj_t * obj, dial_arclabel_dir_t dir)
{
    lv_obj_t * native = dial_arclabel_get_native(obj);
    if(native == NULL) return;

    lv_arclabel_dir_t native_dir = dir == DIAL_ARCLABEL_DIR_COUNTER_CLOCKWISE
                                   ? LV_ARCLABEL_DIR_COUNTER_CLOCKWISE
                                   : LV_ARCLABEL_DIR_CLOCKWISE;
    lv_arclabel_set_dir(native, native_dir);
}

void dial_arclabel_set_text_align(lv_obj_t * obj, dial_arclabel_text_align_t text_align)
{
    lv_obj_t * native = dial_arclabel_get_native(obj);
    if(native == NULL) return;

    lv_arclabel_text_align_t native_align = LV_ARCLABEL_TEXT_ALIGN_CENTER;
    switch(text_align) {
        case DIAL_ARCLABEL_TEXT_ALIGN_LEADING:
            native_align = LV_ARCLABEL_TEXT_ALIGN_LEADING;
            break;
        case DIAL_ARCLABEL_TEXT_ALIGN_TRAILING:
            native_align = LV_ARCLABEL_TEXT_ALIGN_TRAILING;
            break;
        case DIAL_ARCLABEL_TEXT_ALIGN_CENTER:
        default:
            native_align = LV_ARCLABEL_TEXT_ALIGN_CENTER;
            break;
    }

    lv_arclabel_set_text_horizontal_align(native, native_align);
}

void dial_arclabel_set_center_offset_x(lv_obj_t * obj, int32_t center_offset_x)
{
    lv_obj_t * native = dial_arclabel_get_native(obj);
    if(native != NULL) {
        lv_arclabel_set_center_offset_x(native,
                                        center_offset_x < 0 ? 0U : (uint32_t)center_offset_x);
    }
}

void dial_arclabel_set_center_offset_y(lv_obj_t * obj, int32_t center_offset_y)
{
    lv_obj_t * native = dial_arclabel_get_native(obj);
    if(native != NULL) {
        lv_arclabel_set_center_offset_y(native,
                                        center_offset_y < 0 ? 0U : (uint32_t)center_offset_y);
    }
}
