/**
 * @file test_moon.c
 *
 * Host tests for core/moon.c.
 */

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "moon.h"

static int failures = 0;

#define CHECK(cond) do { \
    if(!(cond)) { \
        printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        failures++; \
    } \
} while(0)

#define SYNODIC 29.530588853

/* Hours between the computed phase and a new (target 0) or full (target
 * SYNODIC / 2) moon, wrapping across the start of the cycle. */
static double hours_from(const moon_phase_t * p, double target_days)
{
    double d = p->age_days - target_days;
    while(d > SYNODIC / 2) d -= SYNODIC;
    while(d < -SYNODIC / 2) d += SYNODIC;
    return (d < 0 ? -d : d) * 24.0;
}

/* Solar eclipses happen at new moon and lunar eclipses at full moon, so their
 * published times (UTC, to the minute) are good reference phases. A plain
 * mean month misses some of these by up to 16 hours. */
static void test_eclipse_phases(void)
{
    static const struct { int64_t unix; bool full; const char * what; } events[] = {
        { 1503340200LL, false, "2017-08-21 18:30 solar eclipse" },
        { 1712600460LL, false, "2024-04-08 18:21 solar eclipse" },
        { 1743245880LL, false, "2025-03-29 10:58 solar eclipse" },
        { 1667905320LL, true,  "2022-11-08 11:02 lunar eclipse" },
        { 1741935300LL, true,  "2025-03-14 06:55 lunar eclipse" },
        { 947182440LL,  false, "2000-01-06 18:14 new moon" },
    };

    for(size_t i = 0; i < sizeof events / sizeof events[0]; i++) {
        moon_phase_t p;
        moon_phase_at(events[i].unix, &p);
        double off = hours_from(&p, events[i].full ? SYNODIC / 2 : 0.0);
        if(off >= 1.0) printf("  %s: %.1f h off\n", events[i].what, off);
        CHECK(off < 1.0);
        if(events[i].full) CHECK(p.illuminated > 0.999);
        else CHECK(p.illuminated < 0.001);
    }
}

static void test_waxing_crescent(void)
{
    moon_phase_t p;

    /* 2026-12-10 02:00 UTC, a day after new moon: a thin waxing crescent,
     * about 1% lit (the user's almanac gave 0.8% earlier that evening). */
    moon_phase_at(1796868000LL, &p);
    CHECK(p.waxing);
    CHECK(p.illuminated > 0.005 && p.illuminated < 0.015);

    /* Six hours before a full moon it is still waxing; six after, waning. */
    moon_phase_at(1741935300LL - 6 * 3600, &p);
    CHECK(p.waxing);
    moon_phase_at(1741935300LL + 6 * 3600, &p);
    CHECK(!p.waxing);
}

static void test_negative_time_wraps(void)
{
    moon_phase_t p;

    /* Dates before 2000 must still give a valid age in range. */
    moon_phase_at(0, &p);
    CHECK(p.age_days >= 0.0 && p.age_days < 29.6);
}

static void test_shadow_full_and_new(void)
{
    enum { SIZE = 72 };
    static uint8_t argb[SIZE * SIZE * 4];
    int centre = (SIZE / 2) * SIZE + SIZE / 2;

    /* Full moon (age ~14.77 days): the disc is lit, so the centre is clear. */
    moon_shadow_render(argb, SIZE, 14.77);
    CHECK(argb[centre * 4 + 3] < 20);

    /* New moon (age 0): the disc is dark, so the centre is shadowed. */
    moon_shadow_render(argb, SIZE, 0.0);
    CHECK(argb[centre * 4 + 3] > 120 && argb[centre * 4 + 3] < 180);  /* translucent */

    /* Corners are outside the disc and always transparent. */
    CHECK(argb[0 * 4 + 3] == 0);
}

int main(void)
{
    test_eclipse_phases();
    test_waxing_crescent();
    test_negative_time_wraps();
    test_shadow_full_and_new();

    if(failures == 0) {
        printf("All moon tests passed.\n");
        return 0;
    }
    printf("%d check(s) failed.\n", failures);
    return 1;
}
