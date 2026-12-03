/**
 * @file ntp_udp.h
 *
 * Simulator-only transport: receives NTP packets sent to a local UDP port,
 * so tools/ntp/send_ntp.ps1 can stand in for a real NTP server.
 */

#ifndef NTP_UDP_H
#define NTP_UDP_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/** Bind a non-blocking UDP socket on 127.0.0.1:port. */
bool ntp_udp_open(uint16_t port);

/**
 * Copy the next waiting datagram into `buf`. Never blocks.
 * @return true when a datagram was copied into buf and *len was set
 */
bool ntp_udp_receive(uint8_t * buf, size_t cap, size_t * len);

void ntp_udp_close(void);

#ifdef __cplusplus
}
#endif

#endif /* NTP_UDP_H */
