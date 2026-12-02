# System Architecture

## Overview

The system is divided into four layers:

1. Hardware and board support
2. Services and data acquisition
3. Application state and domain calculations
4. EEZ/LVGL presentation

No network service should update LVGL objects directly. Services publish normalized state updates to the application model, and the UI controller applies those updates while holding the appropriate LVGL lock or running in the UI context.

## Hardware Layer

Target hardware:

- Elecrow 2.1-inch round ESP32-S3 display
- Integrated round LCD
- Integrated touch controller if present on the selected board revision
- Wi-Fi
- Backlight control
- Optional ambient-light sensor in a later revision

Board-specific display, touch, backlight, and power initialization belongs in a board support component. Pin definitions must not be scattered through application modules.

## Data Flow

```text
Wi-Fi manager ---------> Time service -----------+
       |                                          |
       +----------------> Weather service --------+--> Application state
Location/config --------> Astronomy service ------+          |
Flash/NVS --------------> Settings service -------+          v
                                                        UI controller
                                                             |
                                                        EEZ / LVGL
                                                             |
                                                         LCD / touch
```

## Service Responsibilities

### Wi-Fi Manager

- Initialize network interfaces
- Connect and reconnect with backoff
- Publish connection state
- Never contain UI logic

### Time Service

- Configure SNTP
- Track synchronization status
- Convert UTC to configured local time
- Provide monotonic timing for animations

### Weather Service

- Request observations at a conservative interval
- Parse provider responses into provider-independent enums and measurements
- Record update timestamp and stale state
- Cache the last valid observation

### Astronomy Service

- Calculate moon illumination/phase
- Calculate or expose sunrise and sunset
- Determine whether the location is currently in the day or night period
- Be deterministic and unit-testable without LVGL

### Settings Service

- Load and validate persistent settings
- Store user changes in NVS
- Provide defaults for first boot
- Separate secrets from checked-in configuration examples

### UI Controller

- Map application state to EEZ variables and actions
- Convert angles into the units expected by LVGL image transforms
- Apply themes and visibility states
- Handle touch events by dispatching application commands

## Scheduling Model

Suggested execution model:

- LVGL timer/task: board-recommended cadence
- Clock animation update: approximately 20 to 30 Hz, configurable
- Date/theme evaluation: once per minute or on relevant state changes
- Weather refresh: provider-appropriate interval, never every UI frame
- SNTP resynchronization: handled by the time service and IDF facilities

Exact task priorities, stack sizes, and core affinity should be selected after the board example is running and measured.

## Offline Behavior

- Analog time continues from the local system clock.
- Last valid weather data remains visible with a stale indication.
- Moon phase and day/night calculations continue from local time and coordinates.
- Network reconnection occurs in the background.
- The UI must not freeze or repeatedly flash error dialogs.
