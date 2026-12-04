/**
 * @file moon.c
 */

#include "moon.h"

#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* A new moon at 2000-01-06 18:14 UTC, and the mean length of a synodic month. */
#define NEW_MOON_2000_UNIX 947182440LL
#define SYNODIC_MONTH_DAYS 29.530588853
#define SECONDS_PER_DAY 86400.0
#define SHADOW_MAX_ALPHA 0.6        /* lets the moon show through the shadow */
#define SHADOW_GREY 110             /* neutral grey, not black */

static double clamp01(double v)
{
    return v < 0.0 ? 0.0 : (v > 1.0 ? 1.0 : v);
}

/* Uses the mean synodic month, so phase can be off by several hours. That is
 * fine for a visual display but not for astronomy. */
void moon_phase_at(int64_t unix_utc, moon_phase_t * out)
{
    double days = (double)(unix_utc - NEW_MOON_2000_UNIX) / SECONDS_PER_DAY;
    double age = fmod(days, SYNODIC_MONTH_DAYS);
    if(age < 0.0) age += SYNODIC_MONTH_DAYS;

    double angle = 2.0 * M_PI * age / SYNODIC_MONTH_DAYS;

    out->age_days = age;
    out->illuminated = (1.0 - cos(angle)) / 2.0;
    out->waxing = age < SYNODIC_MONTH_DAYS / 2.0;
}

/* The terminator is an ellipse whose width follows the phase angle: it spans
 * the whole disc at new and full moon and the straight half-line at quarters.
 * Computed per pixel so the edge stays smooth at any size. */
void moon_shadow_render(uint8_t * argb, int size, double age_days)
{
    double angle = 2.0 * M_PI * age_days / SYNODIC_MONTH_DAYS;
    double c = cos(angle);
    bool waxing = age_days < SYNODIC_MONTH_DAYS / 2.0;

    double radius = size / 2.0;
    double center = size / 2.0;

    for(int y = 0; y < size; y++) {
        for(int x = 0; x < size; x++) {
            uint8_t * px = argb + ((size_t)y * size + x) * 4;

            /* Normalized coordinates: +1 at the right and bottom edge. */
            double xi = (x + 0.5 - center) / radius;
            double eta = (y + 0.5 - center) / radius;
            double dist = sqrt(xi * xi + eta * eta);

            /* Anti-aliased disc edge. */
            double disc = clamp01((1.0 - dist) * radius + 0.5);

            /* Terminator: an ellipse whose half-width is |cos(angle)|. */
            double s = sqrt(fmax(0.0, 1.0 - eta * eta));
            double t = waxing ? (xi - c * s) : (-xi - c * s);
            double lit = clamp01(0.5 + t * radius);

            double alpha = disc * (1.0 - lit) * SHADOW_MAX_ALPHA;

            /* Neutral grey shadow: equal channels, so byte order does not matter. */
            px[0] = SHADOW_GREY;
            px[1] = SHADOW_GREY;
            px[2] = SHADOW_GREY;
            px[3] = (uint8_t)(alpha * 255.0 + 0.5);
        }
    }
}
