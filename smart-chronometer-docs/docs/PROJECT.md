# Project Vision

## Working Name

Smart Chronometer

## Product Concept

Smart Chronometer is a round, watch-inspired information clock built around an Elecrow 2.1-inch round ESP32-S3 display and a machined bezel. It is not intended to reproduce a particular commercial watch. Its visual language draws from Carrera-style chronographs, moon-phase watches, marine chronometers, and modern astronomical clocks.

The design should feel like a precision instrument rather than a generic digital dashboard. Information is presented as watch-like complications arranged around a central analog clock.

## Primary Dial Layout

- Center: analog hour, minute, and smooth-sweep second hands
- 9 o'clock: current weather icon with temperature overlaid
- 3 o'clock: day and numeric date
- 6 o'clock: graphical moon phase
- Upper dial: configurable location label or product branding

## Product Goals

1. Produce a polished clock that looks intentional inside a machined bezel.
2. Present time, weather, date, and lunar information at a glance.
3. Use geographic location for timezone, weather, sunrise, sunset, and astronomical calculations.
4. Switch automatically between day and night visual themes.
5. Keep all primary information readable on a small round display.
6. Use EEZ Studio as the visual source of truth for screens and bindings.
7. Use ESP-IDF and LVGL 9 for the firmware.
8. Evaluate how effectively Claude or Cursor can build and iterate on the project through MCP-enabled tools.
9. Automate image normalization, pivot detection, and visual validation where practical.

## Non-Goals for the First Release

- Exact replication of a Rolex, Omega, TAG Heuer, or other commercial dial
- Cellular or GPS hardware
- Full smartwatch functionality
- Continuous animated weather backgrounds
- A permanently visible stopwatch or chronograph
- Dependence on cloud services for core timekeeping after initial synchronization

## Design Principles

- Restraint over clutter
- Glanceable complications rather than text-heavy panels
- Watch-like proportions and typography
- Strong contrast and consistent hierarchy
- Graceful operation when Wi-Fi or weather data is unavailable
- Generated EEZ code must not be hand-edited unless the exception is documented
- Hardware-specific code must remain separate from UI and domain logic
