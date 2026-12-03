/**
 * @file clock_time.h
 *
 * Platform-independent clock logic shared by the PC simulator and the ESP32.
 * No sockets, no LVGL: the caller supplies the packet bytes, the current time
 * and the local time, and receives plain values back.
 */

#ifndef CLOCK_TIME_H
#define CLOCK_TIME_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>

/** Minimum size of an NTP packet (RFC 5905). */
#define CLOCK_NTP_PACKET_SIZE 48

/** Hand rotations use tenths of a degree, as LVGL does. */
typedef struct {
    int hour_rotation;      /* 0..3599 */
    int minute_rotation;    /* 0..3599 */
    int second_rotation;    /* 0..3599 */
    int weekday_index;      /* 0 = Monday .. 6 = Sunday, matching the day roller */
    int date_index;         /* 0 = day 1 .. 30 = day 31, matching the date roller */
} clock_time_fields_t;

/** Tracks the offset between NTP time and the local clock. */
typedef struct {
    int64_t offset_s;       /* ntp_utc - local_utc at the last sync */
    bool synced;
} clock_sync_t;

/**
 * Read the transmit timestamp from a server NTP reply.
 *
 * Rejects packets that are too short, unsynchronized (LI = 3), not server
 * mode (4 or 5), kiss-o'-death (stratum 0), or have no transmit timestamp.
 *
 * @param packet    the received bytes
 * @param len       number of bytes received
 * @param unix_utc  set to seconds since 1970-01-01 UTC on success
 * @return true when the packet is usable
 */
bool clock_time_parse_ntp(const uint8_t * packet, size_t len, int64_t * unix_utc);

/**
 * Convert a local broken-down time into hand rotations and roller indices.
 * The caller sets the process time zone before calling localtime().
 */
void clock_time_fields_from_tm(const struct tm * local, clock_time_fields_t * out);

/** Record that NTP reported `ntp_utc` when the local clock read `local_utc`. */
void clock_sync_apply(clock_sync_t * sync, int64_t ntp_utc, int64_t local_utc);

/** Corrected UTC seconds: the local clock plus the last NTP offset. */
int64_t clock_sync_now(const clock_sync_t * sync, int64_t local_utc);

#ifdef __cplusplus
}
#endif

#endif /* CLOCK_TIME_H */
