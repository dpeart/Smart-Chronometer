/**
 * @file test_moon.c
 *
 * Host tests for core/moon.c.
 */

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

/* 2000-01-21 04:40 UTC was a full moon; 2000-01-06 18:14 UTC was a new moon. */
#define UNIX_2000_01_06_1814 947182440LL
#define UNIX_2000_01_21_0440 948429600LL

static void test_known_phases(void)
{
    moon_phase_t p;

    moon_phase_at(UNIX_2000_01_06_1814, &p);
    CHECK(p.illuminated < 0.02);

    /* The mean-month model can be off by about half a day, so only check that
     * the disc is close to fully lit here, not which side of full it is on. */
    moon_phase_at(UNIX_2000_01_21_0440, &p);
    CHECK(p.illuminated > 0.98);
}

static void test_waxing_and_half(void)
{
    moon_phase_t p;

    /* About 7.4 days after new moon: first quarter, roughly half lit. */
    moon_phase_at(UNIX_2000_01_06_1814 + (int64_t)(7.38 * 86400), &p);
    CHECK(p.waxing);
    CHECK(p.illuminated > 0.45 && p.illuminated < 0.55);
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
    test_known_phases();
    test_waxing_and_half();
    test_negative_time_wraps();
    test_shadow_full_and_new();

    if(failures == 0) {
        printf("All moon tests passed.\n");
        return 0;
    }
    printf("%d check(s) failed.\n", failures);
    return 1;
}
