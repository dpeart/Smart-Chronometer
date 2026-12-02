#include "dial_arclabel.h"
#include "lvgl/lvgl.h"

// #include "lv_xml/lv_xml.h"
#include "lv_xml/lv_xml_widget.h"
#include "lv_xml_private/lv_xml_parser.h"
#include "lv_xml_private/parsers/lv_xml_obj_parser.h"

#include <stdlib.h>

static int32_t dial_arclabel_xml_to_int(const char * value)
{
    if(value == NULL) return 0;
    return (int32_t)strtol(value, NULL, 10);
}

static dial_arclabel_dir_t dial_arclabel_dir_from_text(const char * value)
{
    if(value != NULL && lv_streq(value, "counter_clockwise")) {
        return DIAL_ARCLABEL_DIR_COUNTER_CLOCKWISE;
    }
    return DIAL_ARCLABEL_DIR_CLOCKWISE;
}

static dial_arclabel_text_align_t dial_arclabel_text_align_from_text(const char * value)
{
    if(value != NULL && lv_streq(value, "leading")) {
        return DIAL_ARCLABEL_TEXT_ALIGN_LEADING;
    }
    if(value != NULL && lv_streq(value, "trailing")) {
        return DIAL_ARCLABEL_TEXT_ALIGN_TRAILING;
    }
    return DIAL_ARCLABEL_TEXT_ALIGN_CENTER;
}

void * dial_arclabel_xml_create(lv_xml_parser_state_t * state, const char ** attrs)
{
    LV_UNUSED(attrs);
    return dial_arclabel_create(lv_xml_state_get_parent(state));
}

void dial_arclabel_xml_apply(lv_xml_parser_state_t * state, const char ** attrs)
{
    lv_obj_t * obj = lv_xml_state_get_item(state);

    /* Keep standard position, size, flags, and style handling in LVGL. */
    lv_xml_obj_apply(state, attrs);

    for(uint32_t i = 0; attrs != NULL && attrs[i] != NULL; i += 2) {
        const char * name = attrs[i];
        const char * value = attrs[i + 1];

        if(lv_streq("text", name)) {
            dial_arclabel_set_text(obj, value);
        }
        else if(lv_streq("radius", name)) {
            dial_arclabel_set_radius(obj, dial_arclabel_xml_to_int(value));
        }
        else if(lv_streq("start_angle", name)) {
            dial_arclabel_set_start_angle(obj, dial_arclabel_xml_to_int(value));
        }
        else if(lv_streq("angle_span", name)) {
            dial_arclabel_set_angle_span(obj, dial_arclabel_xml_to_int(value));
        }
        else if(lv_streq("dir", name)) {
            dial_arclabel_set_dir(obj, dial_arclabel_dir_from_text(value));
        }
        else if(lv_streq("text_align", name)) {
            dial_arclabel_set_text_align(obj, dial_arclabel_text_align_from_text(value));
        }
        else if(lv_streq("center_offset_x", name)) {
            dial_arclabel_set_center_offset_x(obj, dial_arclabel_xml_to_int(value));
        }
        else if(lv_streq("center_offset_y", name)) {
            dial_arclabel_set_center_offset_y(obj, dial_arclabel_xml_to_int(value));
        }
        /* Unknown attributes are intentionally left to the normal LVGL
         * parser path above; this custom parser does not reject the widget. */
    }
}

/* Call once during application XML/widget initialization, before screens
 * or components containing <dial_arclabel> are instantiated. */
void dial_arclabel_register(void)
{
    lv_xml_register_widget("dial_arclabel", dial_arclabel_xml_create, dial_arclabel_xml_apply);
}
