# Smart Chronometer

A luxury chronometer-inspired smart clock for the Elecrow 2.1-inch round ESP32-S3 display.

The design combines the visual character of Carrera and moon-phase chronographs with information that is useful on a desk or wall clock:

- NTP-synchronized analog time
- Smooth hour, minute, and second hands
- Weather complication at 9 o'clock
- Date complication at 3 o'clock
- Moon-phase complication at 6 o'clock
- Location-aware sunrise and sunset
- Automatic day and night themes
- Touch interaction and optional secondary views
- ESP-IDF, LVGL 9, and EEZ Studio
- AI-assisted implementation through Claude or Cursor and MCP tools

## Documentation

- [Project vision](docs/PROJECT.md)
- [Feature requirements](docs/FEATURE_REQUIREMENTS.md)
- [System architecture](docs/SYSTEM_ARCHITECTURE.md)
- [Software architecture](docs/SOFTWARE_ARCHITECTURE.md)
- [UI specification](docs/UI_SPECIFICATION.md)
- [Asset pipeline](docs/ASSET_PIPELINE.md)
- [MCP setup](docs/MCP_SETUP.md)
- [AI prompts](docs/PROMPTS.md)
- [Future ideas](docs/FUTURE_IDEAS.md)
- [Engineering decisions](docs/DECISIONS.md)

## Proposed Repository Layout

```text
smart-chronometer/
├── README.md
├── docs/
├── assets/
│   ├── dial/
│   ├── hands/
│   ├── moon/
│   ├── weather/
│   └── themes/
├── eez/
├── firmware/
└── tools/
    └── asset_pipeline/
```

## Initial Milestone

Render a visually correct clock in the LVGL simulator at a fixed test time of 10:10:30. Validate the dial center, hand orientation, hand pivots, subdial placement, clipping, and day/night themes before integrating the physical display.
