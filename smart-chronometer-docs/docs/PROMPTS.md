# AI Prompts

These prompts are starting points for Claude Code or Cursor. The agent should first read all repository documentation and inspect the existing tree. Prompts deliberately require evidence such as builds, reports, and screenshots.

## 1. Repository Bootstrap

```text
Read README.md and every file under docs/. Create the proposed repository structure without implementing hardware-specific guesses. Create an ESP-IDF project skeleton with components for board support, application state, time, weather, astronomy, settings, UI control, and generated EEZ UI. Keep generated and custom code separate. Add buildable stubs, configuration examples with no secrets, and a concise change report. Run the build if the ESP-IDF environment is available and report the exact result.
```

## 2. Board Bring-Up

```text
Using the selected Elecrow 2.1-inch round display's official ESP-IDF example as the source of truth, implement the board_support component for display, touch, and backlight. Record the exact board revision, display resolution, controller names, ESP-IDF version, LVGL version, and referenced example in docs/DECISIONS.md. Do not invent pins or controller settings. Build the project and preserve the vendor example's known-good initialization order.
```

## 3. Asset Analysis

```text
Inspect assets/source/. Implement a reproducible image-processing pipeline under tools/asset_pipeline/. Preserve source files. For each hand image, detect orientation and pivot, normalize zero degrees to 12 o'clock, add enough transparent padding to prevent clipping, write processed PNGs, emit assets.generated.json, and produce diagnostic previews. Include confidence and reviewRequired fields. If the pivot cannot be determined confidently, do not guess; create a review report and document the required human input.
```

## 4. EEZ Dial Creation

```text
Read docs/UI_SPECIFICATION.md and the generated asset metadata. Create or update the EEZ Studio project as the visual source of truth. Build a round main dial with weather at 9 o'clock, date at 3 o'clock, moon phase at 6 o'clock, location/branding near 12 o'clock, and analog hands centered on the generated dial center. Bind every dynamic element to documented state. Do not hard-code asset pivots independently of metadata. Generate LVGL output into the designated generated component.
```

## 5. Clock Motion

```text
Implement continuous hand-angle calculations from local time, including fractional seconds. Keep domain calculations independent of LVGL. Apply asset zero-angle corrections through generated metadata. Add tests for 12:00:00, 3:00:00, 6:30:00, and 10:10:30. Ensure only the UI context mutates LVGL objects.
```

## 6. Weather Integration

```text
Implement a provider adapter behind weather_service. Keep provider-specific response codes and JSON outside app_state. Support the normalized weather conditions in FEATURE_REQUIREMENTS.md, timestamps, stale state, caching, metric/imperial units, and graceful offline behavior. Do not commit an API key. Add a documented example configuration and parser tests using saved test fixtures.
```

## 7. Moon Phase and Day/Night

```text
Implement deterministic astronomy calculations for the moon phase and local day/night state using configured location and time. Add tests for known boundary scenarios supplied as test data. Drive the moon complication and theme through normalized app state. Do not make network calls from the UI task.
```

## 8. Visual Validation

```text
Run the simulator with a deterministic test state: 10:10:30, a fixed date, clear weather, a known temperature, and a known moon phase. Capture day and night screenshots. Also capture 12:00:00 for pivot validation. Check that pivots remain visually fixed, hands point to expected markers, assets do not clip, complications fit the circular safe area, and text remains readable. Record findings and exact corrections. Do not claim physical-display validation.
```

## 9. Review Prompt

```text
Review the current repository against all P0 requirements. Identify missing, incomplete, untested, or undocumented items. Inspect generated-code boundaries, concurrency, error handling, secret management, image metadata, and simulator evidence. Make only low-risk fixes. Produce a prioritized remaining-work list with file references and verification steps.
```
