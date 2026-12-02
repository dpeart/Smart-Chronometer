# Smart Chronometer

A round, watch-inspired smart clock project for an Elecrow 2.1-inch ESP32-S3 display. The design brings together analog time, weather, date, and moon-phase information in a chronometer-style layout.

> **Project status:** Early prototype. The repository currently contains the LVGL Pro UI project, design assets, project documentation, and a desktop LVGL simulator. Hardware firmware and the planned time, weather, and astronomy integrations are still in development.

## Project contents

- [`lvgl_ui_project/`](lvgl_ui_project/) — LVGL Pro screens, components, widgets, fonts, and source assets.
- [`lvgl_vscode_project/`](lvgl_vscode_project/) — CMake-based desktop simulator for LVGL.
- [`images/`](images/) — Clock-face, hand, moon, and weather design assets.
- [`smart-chronometer-docs/`](smart-chronometer-docs/) — Product vision, requirements, architecture, UI specification, and engineering notes.

## Simulator

The simulator uses CMake and downloads LVGL during its first configure. See [`lvgl_vscode_project/README.md`](lvgl_vscode_project/README.md) for platform-specific prerequisites and setup.

From the repository root, configure and build with:

```powershell
cmake -S lvgl_vscode_project -B lvgl_vscode_project/build
cmake --build lvgl_vscode_project/build
```

The simulator executable is created under `lvgl_vscode_project/build/bin/`. The exported LVGL UI code is not currently checked in; `*_gen.c` and `*_gen.h` files are ignored, so regenerate them from the LVGL Pro project before building with the UI.

## Design goals

- Present local time with analog hour, minute, and second hands.
- Arrange weather, date, and moon phase as watch-style dial complications.
- Support readable day and night themes and location-aware sunrise and sunset.
- Keep the UI responsive when network services are unavailable.

These are project goals; not all features are implemented yet. See the [feature requirements](smart-chronometer-docs/docs/FEATURE_REQUIREMENTS.md) for detail.

## Documentation

Start with the [project overview](smart-chronometer-docs/README.md), then see the [project vision](smart-chronometer-docs/docs/PROJECT.md), [system architecture](smart-chronometer-docs/docs/SYSTEM_ARCHITECTURE.md), and [UI specification](smart-chronometer-docs/docs/UI_SPECIFICATION.md).
