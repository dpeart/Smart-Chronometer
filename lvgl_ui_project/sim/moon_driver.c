/**
 * @file moon_driver.c
 */

#include "lvgl.h"
#include "moon.h"
#include "moon_driver.h"
#include "clock_driver.h"
#include UI_HEADER

/* The moon disc spans 62 px inside its 72 px artwork (alpha bounds 5..66). */
#define MOON_SIZE 62
#define UPDATE_PERIOD_MS 60000

static uint8_t shadow_pixels[MOON_SIZE * MOON_SIZE * 4];
static lv_image_dsc_t shadow_dsc;

/* Phase changes slowly, so once a minute is plenty; the shadow buffer is
 * redrawn and handed to the bound image through its subject. */
static void update_moon(lv_timer_t * timer)
{
    LV_UNUSED(timer);

    moon_phase_t phase;
    moon_phase_at((int64_t)clock_driver_now_utc(), &phase);

    moon_shadow_render(shadow_pixels, MOON_SIZE, phase.age_days);
    lv_subject_set_pointer(subject_clock_moon_shadow, &shadow_dsc);
}

void moon_driver_init(void)
{
    shadow_dsc.header.magic = LV_IMAGE_HEADER_MAGIC;
    shadow_dsc.header.cf = LV_COLOR_FORMAT_ARGB8888;
    shadow_dsc.header.flags = 0;
    shadow_dsc.header.w = MOON_SIZE;
    shadow_dsc.header.h = MOON_SIZE;
    shadow_dsc.header.stride = MOON_SIZE * 4;
    shadow_dsc.data_size = sizeof shadow_pixels;
    shadow_dsc.data = shadow_pixels;

    lv_timer_create(update_moon, UPDATE_PERIOD_MS, NULL);
    update_moon(NULL);
}
