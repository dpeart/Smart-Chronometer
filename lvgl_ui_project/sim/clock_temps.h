/**
 * @file clock_temps.h
 *
 * Chooses the temperatures shown on the clock face. Outdoor comes from the Home
 * Assistant outdoor sensor when one is set up and reporting, otherwise from the
 * forecast. Indoor is shown only when an indoor sensor is set up; the clock
 * face then marks the two readings with a pine tree and a house.
 * Call from the LVGL thread only.
 */

#ifndef CLOCK_TEMPS_H
#define CLOCK_TEMPS_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>

/** The forecast's current temperature (°F). */
void clock_temps_set_forecast_outdoor(double temp_f);

/** The Home Assistant outdoor sensor; `valid` is false when unset or stale. */
void clock_temps_set_ha_outdoor(bool valid, double temp_f);

/**
 * The Home Assistant indoor sensor.
 * @param configured  false hides the indoor reading
 * @param valid       false shows "--" while the sensor is set up but not reporting
 */
void clock_temps_set_ha_indoor(bool configured, bool valid, double temp_f);

#ifdef __cplusplus
}
#endif

#endif /* CLOCK_TEMPS_H */
