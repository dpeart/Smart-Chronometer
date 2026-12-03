/**
 * @file location.h
 *
 * Where the clock is: a fixed default from location_config.h, or the
 * approximate location from an IP lookup at startup.
 */

#ifndef LOCATION_H
#define LOCATION_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stddef.h>

#define LOCATION_TEXT_MAX 48

typedef struct {
    char city[LOCATION_TEXT_MAX];
    double latitude;
    double longitude;
    char timezone[LOCATION_TEXT_MAX];   /* IANA name from the lookup, e.g. "America/New_York" */
} location_t;

/** Fill `loc` from the fixed defaults in location_config.h. */
void location_set_default(location_t * loc);

/** Path and query for the ip-api.com lookup (plain HTTP on the free tier). */
const char * location_ip_api_path(void);

/**
 * Read an ip-api.com JSON reply into `out`. `out` is only changed on success.
 * @return true when the lookup reported success with coordinates
 */
bool location_parse_ip_api(const char * json, location_t * out);

#ifdef __cplusplus
}
#endif

#endif /* LOCATION_H */
