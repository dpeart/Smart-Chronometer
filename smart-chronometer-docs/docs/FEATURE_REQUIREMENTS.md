# Feature Requirements

## Priority Definitions

- **P0:** required for the first working prototype
- **P1:** required for the first polished release
- **P2:** desirable after the main design is stable

## Timekeeping

### P0

- Synchronize local time from SNTP/NTP after Wi-Fi connection.
- Continue timekeeping using the ESP32 system clock when offline.
- Display analog hour, minute, and second hands.
- Move the hour and minute hands continuously rather than in whole-unit steps.
- Support a smooth second-hand sweep at a configurable UI update rate.
- Store and apply a timezone configuration.

### P1

- Resynchronize periodically without visible hand jumps.
- Show a subtle status indication when time has never synchronized.
- Preserve valid time through short network interruptions.

## Weather Complication

### P0

- Display a condition icon in the 9 o'clock subdial.
- Overlay the current temperature on the icon without obscuring recognition.
- Support clear, partly cloudy, cloudy, rain, thunderstorm, snow, fog, and unknown states.
- Show the age or stale state of weather data internally for diagnostics.

### P1

- Cache the last successful weather observation.
- Apply a distinct but unobtrusive stale-data treatment.
- Allow touch to cycle the subdial among temperature, humidity, wind, and pressure.
- Prevent API access from the LVGL/UI thread.

## Date Complication

### P0

- Display the day of week and numeric day at 3 o'clock.
- Update at local midnight.
- Use locale-independent internal data and a configurable display format.

### P1

- Provide a watch-like date-wheel transition or short cross-fade.
- Optionally show the abbreviated month.

## Moon Phase Complication

### P0

- Display a graphical moon phase at 6 o'clock.
- Calculate phase from date and time without requiring a network request.
- Represent the full continuous phase rather than only eight static labels when practical.
- Provide deterministic test inputs for new, quarter, full, and three-quarter phases.

### P1

- Use a high-resolution moon texture and illumination mask.
- Show waxing versus waning correctly.
- Allow touch to reveal the next major phase, moonrise, or moonset if those calculations are implemented.

## Location and Astronomy

### P0

- Store latitude, longitude, location label, timezone identifier, and units.
- Use location for weather requests and local day/night behavior.
- Calculate sunrise and sunset locally or obtain them as part of a documented provider response.

### P1

- Automatically switch themes at local sunrise and sunset.
- Provide configurable offsets around sunrise and sunset.
- Offer a manual day/night override for testing.

## Themes

### P0

- Provide day and night themes.
- Ensure all hands, markers, icons, and text remain legible in both themes.
- Permit theme selection through application state rather than rebuilding the screen.

### P1

- Fade between themes without blocking UI updates.
- Include at least one premium visual theme, such as deep blue, meteorite-inspired, observatory, or classic cream.
- Support brightness differences between day and night.

## Touch Interaction

### P1

- Tap weather subdial to cycle secondary measurements.
- Tap moon subdial for lunar details.
- Tap date subdial for a compact calendar/details view.
- Long-press the center to open settings.
- Provide touch targets larger than the visible complication where possible.

## Reliability

### P0

- UI must remain responsive during Wi-Fi connection, DNS, HTTP, parsing, and NVS operations.
- Recover from missing or malformed weather data.
- Avoid displaying uninitialized values.
- Log synchronization, provider, parsing, and theme events.
- Keep credentials and API keys out of version control.

## Configuration

### P0

- Wi-Fi SSID and secret
- Weather provider/API key
- Latitude and longitude
- Location label
- Timezone
- Temperature units
- Day/night brightness

### P2

- Local configuration web page
- Captive-portal onboarding
- OTA firmware updates

## Rotary Encoder / Bezel Navigation

### P0

- Support navigation using the Elecrow rotary bezel encoder.
- Rotating the bezel shall switch between primary application screens.
- The default screen shall be the analog clock face.
- Screen-to-screen transitions shall not block UI updates.
- Provide at minimum the following screens:
  - Clock
  - Weather
  - Calendar
  - Moon Phase
  - Settings
- Preserve the currently selected screen until changed by the user.
- Encoder input shall remain responsive during network activity and weather updates.

### P1

- Support short-press selection using the encoder button.
- Support long-press return-to-home behavior.
- Provide animated transitions between screens.
- Display visual feedback indicating the next and previous available screens while rotating.
- Remember the last selected screen across reboots.

### P1 - Weather Screen

- Provide a dedicated full-screen weather view.
- Display current conditions, temperature, humidity, pressure, and wind.
- Provide a 10-day weather forecast.
- Allow encoder rotation to scroll through forecast days when required by screen layout.
- Indicate weather data age and stale status.

### P1 - Calendar Screen

- Provide a dedicated full-screen calendar view.
- Display a monthly calendar with the current day highlighted.
- Allow encoder rotation to move the selected day.
- Display appointments and events for the selected date.
- Support future integration with Outlook and/or Google Calendar providers.

### P1 - Moon & Astronomy Screen

- Provide a dedicated full-screen moon phase view.
- Display current moon phase, illumination percentage, waxing/waning state, moonrise, and moonset.
- Display sunrise and sunset times.
- Allow encoder rotation to browse future dates.
- Update lunar and astronomical information for the selected date.

### P2

- Circular watch-style navigation overlay when rotating the bezel.
- Time Machine mode allowing bezel rotation to preview future hours and days.
- Forecast weather, solar, and lunar conditions for the selected future time.
- Configurable encoder sensitivity and acceleration.