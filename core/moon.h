/**
 * @file moon.h
 *
 * Moon phase from the date and time, and the shadow image drawn over the
 * full-moon artwork. Pure math: no time zones, no network, no LVGL.
 */

#ifndef MOON_H
#define MOON_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    double age_days;        /* phase as days since new moon at the mean rate, 0 .. ~29.53
                               (the true elongation / 360 x the synodic month) */
    double illuminated;     /* 0.0 new .. 1.0 full */
    bool waxing;            /* true from new moon to full moon */
} moon_phase_t;

/** Phase at a UTC time given as seconds since 1970-01-01. */
void moon_phase_at(int64_t unix_utc, moon_phase_t * out);

/**
 * Fill a square ARGB8888 buffer with a translucent grey shadow over the dark
 * part of the moon. Pixels outside the disc are fully transparent; the terminator has a
 * one-pixel soft edge.
 *
 * @param argb       size * size * 4 bytes
 * @param size       width and height in pixels
 * @param age_days   days since the last new moon
 */
void moon_shadow_render(uint8_t * argb, int size, double age_days);

#ifdef __cplusplus
}
#endif

#endif /* MOON_H */
