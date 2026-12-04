/**
 * @file clock_driver.c
 */

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "lvgl.h"
#include "clock_driver.h"
#include "clock_time.h"
#include "ntp_udp.h"
#include UI_HEADER

/* Send packets here with tools/ntp/send_ntp.ps1. */
#define NTP_UDP_PORT 12300
#define POLL_PERIOD_MS 50

static clock_sync_t sync;

static void set_timezone(const char * tz_posix)
{
    /* NULL keeps the PC's own time zone, which Windows already knows. */
    if(tz_posix == NULL) return;
#ifdef _WIN32
    _putenv_s("TZ", tz_posix);
    _tzset();
#else
    setenv("TZ", tz_posix, 1);
    tzset();
#endif
}

/* Writing the subjects is all the UI needs: the bound hands and rollers redraw
 * themselves when a value changes. */
static void apply_fields(const clock_time_fields_t * f)
{
    lv_subject_set_int(subject_clock_hour_hand_rotation, f->hour_rotation);
    lv_subject_set_int(subject_clock_minute_hand_rotation, f->minute_rotation);
    lv_subject_set_int(subject_clock_second_hand_rotation, f->second_rotation);
    lv_subject_set_int(subject_clock_day_index, f->weekday_index);
    lv_subject_set_int(subject_clock_date_index, f->date_index);
}

/* Runs on the LVGL timer, so it shares the UI lock and can set subjects
 * directly. Every pass re-reads the clock, so the hands keep moving between
 * NTP packets. */
static void poll_cb(lv_timer_t * timer)
{
    LV_UNUSED(timer);

    uint8_t packet[CLOCK_NTP_PACKET_SIZE + 64];
    size_t len = 0;
    int64_t ntp_utc = 0;

    while(ntp_udp_receive(packet, sizeof packet, &len)) {
        if(clock_time_parse_ntp(packet, len, &ntp_utc)) {
            clock_sync_apply(&sync, ntp_utc, (int64_t)time(NULL));
        }
    }

    time_t now = (time_t)clock_sync_now(&sync, (int64_t)time(NULL));
    const struct tm * local = localtime(&now);
    if(local == NULL) return;

    clock_time_fields_t fields;
    clock_time_fields_from_tm(local, &fields);
    apply_fields(&fields);
}

int64_t clock_driver_now_utc(void)
{
    return clock_sync_now(&sync, (int64_t)time(NULL));
}

void clock_driver_init(const char * tz_posix)
{
    set_timezone(tz_posix);

    if(!ntp_udp_open(NTP_UDP_PORT)) {
        printf("NTP: could not open UDP port %d; using the PC clock\n", NTP_UDP_PORT);
    }

    lv_timer_create(poll_cb, POLL_PERIOD_MS, NULL);
    poll_cb(NULL);
}
