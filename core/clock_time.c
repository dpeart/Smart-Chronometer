/**
 * @file clock_time.c
 */

#include "clock_time.h"

/* Seconds from 1900-01-01 (NTP epoch) to 1970-01-01 (Unix epoch). */
#define NTP_UNIX_EPOCH_OFFSET 2208988800LL

#define HOUR_TENTHS_PER_HOUR 300     /* 30 degrees */
#define HOUR_TENTHS_PER_MINUTE 5     /* 0.5 degrees */
#define MINUTE_TENTHS_PER_MINUTE 60  /* 6 degrees */
#define SECOND_TENTHS_PER_SECOND 60  /* 6 degrees */
#define FULL_TURN_TENTHS 3600

static uint32_t read_u32_be(const uint8_t * p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8) | (uint32_t)p[3];
}

/* Rejecting unsynchronized, client-mode, and kiss-o'-death replies keeps a
 * bad server from setting the clock to nonsense. */
bool clock_time_parse_ntp(const uint8_t * packet, size_t len, int64_t * unix_utc)
{
    if(packet == NULL || unix_utc == NULL || len < CLOCK_NTP_PACKET_SIZE) return false;

    uint8_t leap_indicator = packet[0] >> 6;
    uint8_t mode = packet[0] & 0x07;
    uint8_t stratum = packet[1];

    if(leap_indicator == 3) return false;                 /* clock not synchronized */
    if(mode != 4 && mode != 5) return false;              /* not a server reply */
    if(stratum == 0) return false;                        /* kiss-o'-death */

    /* Transmit timestamp: seconds at bytes 40..43, fraction at 44..47. */
    uint32_t ntp_seconds = read_u32_be(packet + 40);
    if(ntp_seconds == 0) return false;

    *unix_utc = (int64_t)ntp_seconds - NTP_UNIX_EPOCH_OFFSET;
    return true;
}

/* Hands sweep continuously, so the hour and minute hands also move with the
 * minutes and seconds, not in whole steps. */
void clock_time_fields_from_tm(const struct tm * local, clock_time_fields_t * out)
{
    int hour = local->tm_hour % 12;
    int minute = local->tm_min;
    int second = local->tm_sec;

    out->hour_rotation = (hour * HOUR_TENTHS_PER_HOUR +
                          minute * HOUR_TENTHS_PER_MINUTE +
                          second / 12) % FULL_TURN_TENTHS;
    out->minute_rotation = (minute * MINUTE_TENTHS_PER_MINUTE +
                            second) % FULL_TURN_TENTHS;
    out->second_rotation = (second * SECOND_TENTHS_PER_SECOND) % FULL_TURN_TENTHS;

    /* struct tm: Sunday = 0. The roller starts on Monday. */
    out->weekday_index = (local->tm_wday + 6) % 7;
    out->date_index = local->tm_mday - 1;
}

/* Store the difference rather than the NTP time itself, so the local clock
 * keeps running between packets and needs no system time change. */
void clock_sync_apply(clock_sync_t * sync, int64_t ntp_utc, int64_t local_utc)
{
    sync->offset_s = ntp_utc - local_utc;
    sync->synced = true;
}

int64_t clock_sync_now(const clock_sync_t * sync, int64_t local_utc)
{
    return sync->synced ? local_utc + sync->offset_s : local_utc;
}
