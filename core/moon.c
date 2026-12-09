/**
 * @file moon.c
 */

#include "moon.h"

#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* The mean length of a synodic month (new moon to new moon). */
#define SYNODIC_MONTH_DAYS 29.530588853
#define SECONDS_PER_DAY 86400.0
#define SHADOW_MAX_ALPHA 0.6        /* lets the moon show through the shadow */
#define SHADOW_GREY 110             /* neutral grey, not black */

static double clamp01(double v)
{
    return v < 0.0 ? 0.0 : (v > 1.0 ? 1.0 : v);
}

static double deg_sin(double degrees)
{
    return sin(degrees * M_PI / 180.0);
}

/* The Moon's elongation from the Sun in degrees (0 new, 180 full), from
 * Meeus, Astronomical Algorithms, ch. 47-48: the mean elongation D plus the
 * six largest periodic terms. The real Moon speeds up and slows down along its
 * orbit, so a mean month alone can be 16 hours off; these terms bring that to
 * within about half an hour (checked against eclipse times in test_moon.c). */
static double elongation_degrees(int64_t unix_utc)
{
    double jd = (double)unix_utc / SECONDS_PER_DAY + 2440587.5;
    double t = (jd - 2451545.0) / 36525.0;         /* Julian centuries from J2000 */

    double d = 297.8501921 + 445267.1114034 * t - 0.0018819 * t * t;  /* mean elongation */
    double m = 357.5291092 + 35999.0502909 * t;                       /* Sun's mean anomaly */
    double mp = 134.9633964 + 477198.8675055 * t + 0.0087414 * t * t; /* Moon's mean anomaly */

    double e = d
               + 6.289 * deg_sin(mp)
               - 2.100 * deg_sin(m)
               + 1.274 * deg_sin(2.0 * d - mp)
               + 0.658 * deg_sin(2.0 * d)
               + 0.214 * deg_sin(2.0 * mp)
               + 0.110 * deg_sin(d);

    e = fmod(e, 360.0);
    return e < 0.0 ? e + 360.0 : e;
}

/* age_days is the true phase expressed in days at the mean rate, so the
 * shadow drawn from it matches the sky. */
void moon_phase_at(int64_t unix_utc, moon_phase_t * out)
{
    double elongation = elongation_degrees(unix_utc);
    double age = elongation / 360.0 * SYNODIC_MONTH_DAYS;

    double angle = elongation * M_PI / 180.0;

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
