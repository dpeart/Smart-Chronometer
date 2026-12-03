/**
 * @file location_config.h
 *
 * Fallback location for the clock. Shared by the simulator and the ESP32 build.
 * When LOCATION_AUTO_DETECT is 1, the clock looks up its approximate location
 * at startup and these values are used only until that succeeds.
 */

#ifndef LOCATION_CONFIG_H
#define LOCATION_CONFIG_H

#define LOCATION_AUTO_DETECT 1

#define LOCATION_DEFAULT_CITY     "Goshen"
#define LOCATION_LATITUDE         37.9878
#define LOCATION_LONGITUDE        -79.4773
#define LOCATION_DEFAULT_TIMEZONE "America/New_York"

/* POSIX time zone for the clock. Not yet derived from the detected zone. */
#define LOCATION_TZ "EST5EDT,M3.2.0,M11.1.0"

#endif /* LOCATION_CONFIG_H */
