/**
 * @file test_clock_time.c
 *
 * Host tests for core/clock_time.c. Build and run with any C99 compiler:
 *   gcc -std=c99 -Wall -I core core/clock_time.c core/tests/test_clock_time.c -o test_clock_time
 */

#include <stdio.h>
#include <string.h>

#include "clock_time.h"

static int failures = 0;

#define CHECK(cond) do { \
    if(!(cond)) { \
        printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        failures++; \
    } \
} while(0)

/* 2026-01-01 00:00:00 UTC, which is 3976214400 seconds since 1900. */
#define NTP_2026_01_01 3976214400ULL

static void build_packet(uint8_t * p, uint8_t li_vn_mode, uint8_t stratum, uint32_t tx_seconds)
{
    memset(p, 0, CLOCK_NTP_PACKET_SIZE);
    p[0] = li_vn_mode;
    p[1] = stratum;
    p[40] = (uint8_t)(tx_seconds >> 24);
    p[41] = (uint8_t)(tx_seconds >> 16);
    p[42] = (uint8_t)(tx_seconds >> 8);
    p[43] = (uint8_t)tx_seconds;
}

static void test_parse_valid_server_reply(void)
{
    uint8_t p[CLOCK_NTP_PACKET_SIZE];
    int64_t unix_utc = 0;

    build_packet(p, 0x1C, 2, (uint32_t)NTP_2026_01_01); /* LI 0, VN 3, mode 4 */
    CHECK(clock_time_parse_ntp(p, sizeof p, &unix_utc));
    CHECK(unix_utc == 1767225600LL);
}

static void test_parse_rejects_bad_packets(void)
{
    uint8_t p[CLOCK_NTP_PACKET_SIZE];
    int64_t unix_utc = 0;

    build_packet(p, 0x1C, 2, (uint32_t)NTP_2026_01_01);
    CHECK(!clock_time_parse_ntp(p, 47, &unix_utc));              /* short */

    build_packet(p, 0xDC, 2, (uint32_t)NTP_2026_01_01);          /* LI 3: unsynchronized */
    CHECK(!clock_time_parse_ntp(p, sizeof p, &unix_utc));

    build_packet(p, 0x1B, 2, (uint32_t)NTP_2026_01_01);          /* mode 3: client */
    CHECK(!clock_time_parse_ntp(p, sizeof p, &unix_utc));

    build_packet(p, 0x1C, 0, (uint32_t)NTP_2026_01_01);          /* stratum 0: KoD */
    CHECK(!clock_time_parse_ntp(p, sizeof p, &unix_utc));

    build_packet(p, 0x1C, 2, 0);                                 /* no transmit time */
    CHECK(!clock_time_parse_ntp(p, sizeof p, &unix_utc));
}

static void test_fields_at_10_10_30(void)
{
    struct tm t;
    clock_time_fields_t f;

    memset(&t, 0, sizeof t);
    t.tm_hour = 10;
    t.tm_min = 10;
    t.tm_sec = 30;
    t.tm_mday = 1;
    t.tm_wday = 4;                   /* Thursday, 2026-01-01 */

    clock_time_fields_from_tm(&t, &f);
    CHECK(f.hour_rotation == 3052);   /* 10h*30 + 10m*0.5 + 30s/120 */
    CHECK(f.minute_rotation == 630);  /* 10m*6 + 30s*0.1 */
    CHECK(f.second_rotation == 1800); /* 30s*6 */
    CHECK(f.weekday_index == 3);      /* Thursday with Monday = 0 */
    CHECK(f.date_index == 0);         /* day 1 */
}

static void test_fields_at_three_and_wrap(void)
{
    struct tm t;
    clock_time_fields_t f;

    memset(&t, 0, sizeof t);
    t.tm_hour = 15;                   /* 3 PM: hour hand at 3 o'clock */
    t.tm_wday = 0;                    /* Sunday */
    t.tm_mday = 31;

    clock_time_fields_from_tm(&t, &f);
    CHECK(f.hour_rotation == 900);
    CHECK(f.weekday_index == 6);      /* Sunday is the last roller entry */
    CHECK(f.date_index == 30);
}

static void test_sync_offset(void)
{
    clock_sync_t s = { 0, false };

    CHECK(clock_sync_now(&s, 500) == 500);         /* unsynced: local clock */
    clock_sync_apply(&s, 1000, 500);
    CHECK(clock_sync_now(&s, 600) == 1100);        /* local advanced 100 s */
}

int main(void)
{
    test_parse_valid_server_reply();
    test_parse_rejects_bad_packets();
    test_fields_at_10_10_30();
    test_fields_at_three_and_wrap();
    test_sync_offset();

    if(failures == 0) {
        printf("All clock_time tests passed.\n");
        return 0;
    }
    printf("%d check(s) failed.\n", failures);
    return 1;
}
