# Software Architecture

## Proposed ESP-IDF Layout

```text
firmware/
├── CMakeLists.txt
├── sdkconfig.defaults
├── main/
│   ├── CMakeLists.txt
│   └── app_main.c
└── components/
    ├── board_support/
    ├── app_model/
    ├── time_service/
    ├── weather_service/
    ├── astronomy_service/
    ├── settings_service/
    ├── ui_controller/
    └── eez_ui/
```

The `eez_ui` component contains generated output and should be regenerated from the `.eez-project` file. Custom code belongs outside that component unless EEZ explicitly provides a designated user-code extension point.

## Application State

```c
typedef enum {
    WEATHER_UNKNOWN,
    WEATHER_CLEAR,
    WEATHER_PARTLY_CLOUDY,
    WEATHER_CLOUDY,
    WEATHER_RAIN,
    WEATHER_THUNDERSTORM,
    WEATHER_SNOW,
    WEATHER_FOG
} weather_condition_t;

typedef enum {
    THEME_DAY,
    THEME_NIGHT,
    THEME_MANUAL_DAY,
    THEME_MANUAL_NIGHT
} theme_mode_t;

typedef struct {
    float hour_angle_deg;
    float minute_angle_deg;
    float second_angle_deg;
    bool time_synchronized;

    int year;
    int month;
    int day;
    int weekday;

    float temperature;
    float humidity;
    float pressure;
    float wind_speed;
    weather_condition_t weather;
    bool weather_valid;
    bool weather_stale;

    double moon_phase_fraction;
    double moon_illumination;
    bool moon_waxing;

    bool is_daytime;
    theme_mode_t theme;
    bool wifi_connected;
} app_state_t;
```

The exact representation may change, but UI-facing state should remain normalized and independent of the weather provider and board driver.

## Hand Angle Calculations

For local time `h:m:s` with fractional seconds `f`:

```text
second = 6 * (s + f)
minute = 6 * (m + (s + f) / 60)
hour   = 30 * ((h mod 12) + m / 60 + (s + f) / 3600)
```

The UI controller converts degrees to LVGL's configured image rotation unit. Any asset-specific zero-angle correction is applied from generated asset metadata, not embedded as unexplained constants.

## Concurrency Rules

- Only the UI context may mutate LVGL objects.
- Service tasks may publish data through queues, event groups, or a guarded application-state mechanism.
- HTTP callbacks must not perform UI work.
- Long-running image processing occurs on the development machine, never on the device.
- Avoid a global mutable state object accessed without synchronization.

## Error Handling

- Return `esp_err_t` from service initialization and operational functions where appropriate.
- Log actionable context without logging credentials.
- Distinguish unavailable data from valid zero values.
- Preserve the last known good state after transient provider errors.
- Provide a diagnostics build option with additional status labels or a diagnostics screen.

## Testing

Host-side or component tests should cover:

- Hand-angle calculations
- Date rollover
- Timezone and daylight-saving transitions
- Weather-code normalization
- Moon-phase boundary cases
- Day/night transitions around sunrise and sunset
- Settings validation

Visual tests should use fixed scenarios and simulator screenshots.
