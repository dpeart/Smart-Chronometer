# Smart Chronometer — Project Context

## Project identity

- **Project name:** Smart Chronometer (the local repository folder is `DigitalClock`).
- **Purpose:** A watch-inspired information clock for the Makerfabs MaTouch ESP32-S3 Rotary IPS Display 2.1" (ST7701).
- **Visual direction:** A precision-instrument dial with chronograph and moon-phase influences. Evoke the genre without copying a specific commercial watch.
- **Repository:** <https://github.com/dpeart/Smart-Chronometer> (public; default branch `main`). The Git repository root is this `DigitalClock` folder; `lvgl_ui_project/` is a subfolder of it.
- **Status:** Early prototype. The LVGL UI, desktop simulator, and data services (time, weather, location, moon) run in the Windows simulator. The ESP32 firmware does not exist yet.

## Product concept

The primary screen combines analog time and watch-style complications:

- Center: hour, minute, and second hands.
- 9 o’clock: weather icon and temperature.
- 3 o’clock: day and date rollers (display only; they follow the clock).
- 6 o’clock: moon-phase graphic with a translucent shadow for the dark part.
- Upper dial: location label and the forecast.

Weather screen: current conditions, a four-day forecast with 24-hour rain-chance bars per day, and a historical comparison label ("+14° HI / -1° LO", the forecast high and low minus the 10-year average for this calendar date).

Longer-term goals include offline timekeeping after synchronization, day/night themes, and touch interactions. These are goals, not claims that everything is implemented.

## Repository map

- `core/` — platform-independent C shared with the ESP32. No sockets, no LVGL.
  - `clock_time.c/.h`: NTP reply parsing, time-to-hand angles, weekday and date indices, sync offset.
  - `weather.c/.h`: Open-Meteo request paths, forecast and archive parsing, WMO code to description and icon, 24-hour precipitation bins, weekday from ISO date.
  - `location.c/.h`: default location and ip-api.com reply parsing.
  - `location_config.h`: fallback city, coordinates, IANA zone name, and the POSIX time zone string for the clock.
  - `moon.c/.h`: moon phase from UTC time and the shadow mask rendered into an ARGB buffer.
  - `config.c/.h`: user settings (location, Home Assistant) with defaults, validation, and JSON in and out. An empty token from the page keeps the saved one.
  - `ha.c/.h`: Home Assistant address, token and entity ID checks, the `/api/states/<entity>` path, and reading a temperature state (°C, °F or K to °F).
  - `web/config_page.html`: the settings page, served as is by the simulator and later the ESP32.
  - `tests/`: host tests for each module (`test_clock_time.c`, `test_weather.c`, `test_location.c`, `test_moon.c`, `test_config.c`, `test_ha.c`).
- `lvgl_ui_project/` — LVGL Pro XML project: `globals.xml`, `screens/`, `components/`, `widgets/`, and authored image assets.
  - `sim/`: Windows simulator glue, built by `sim/CMakeLists.txt`.
    - `ntp_udp.c`: non-blocking UDP listener on 127.0.0.1:12300.
    - `clock_driver.c`: reads NTP packets, sets the hand and day/date subjects every 50 ms.
    - `http_get.c`: WinHTTP GET, HTTPS or plain HTTP.
    - `weather_driver.c`: worker thread for the IP lookup, forecast, and archive; applies results to subjects every 500 ms.
    - `moon_driver.c`: moon shadow subject, updated every minute.
    - `config_store.c`: current settings behind a lock, saved to `%APPDATA%\SmartChronometer\config.json` (outside the repo: it holds the HA token). Drivers poll `config_store_version()` for changes.
    - `config_server.c`: settings page and JSON API on http://127.0.0.1:8080/ (worker thread, loopback only; checks the Host header and requires `application/json` for POST, so other sites in the browser cannot change settings).
    - `ha_driver.c`: polls the HA indoor and outdoor sensors every 60 s (at once after a settings change) on a worker thread.
    - `clock_temps.c`: picks the clock face's temperatures: the HA outdoor sensor when set and fresh (under 10 min), otherwise the forecast; indoor only when an indoor sensor is set.
    - `embed_text.cmake`: turns `config_page.html` into a C array at build time.
    - `main.c`: starts all drivers after the UI is created.
- `lvgl_vscode_project/` — separate older simulator project (CMake, Windows driver or SDL). Not the one used for the work above.
- `tools/ntp/send_ntp.ps1` — sends a test NTP reply to the simulator.
- `tools/marks/make_marks.py` — draws the white house and pine temperature marks into `lvgl_ui_project/images/`.
- `images/` — original design art and source collections.
- `smart-chronometer-docs/` — product vision, requirements, architecture, UI specification, asset pipeline, and engineering notes.
- `.vscode/` (repo root) — launch and build tasks for the simulator. Open the repo root in VS Code.

## Build, run, and test

- **Regenerate the UI first.** After any XML change, run Ctrl+B in the LVGL Editor (or `lvglpro generate` once the CLI is set up). The generated `*_gen.c/h` files are not in Git and are not the source of truth.
- **Build the simulator:** `cmake --build lvgl_ui_project/build --target lvgl_simulator`. The build fetches LVGL v9.6.0 and cJSON v1.7.18. `CMAKE_POLICY_VERSION_MINIMUM 3.5` is set because cJSON declares an old CMake minimum.
- **Run:** F5 with the "Debug LVGL Simulator (MSVC)" configuration in the repo-root `.vscode/launch.json`, or run `lvgl_ui_project/build/bin/lvgl_simulator.exe` from `lvgl_ui_project/`. Close the simulator before rebuilding; Windows locks the executable.
- **Core tests (MSVC):** from a Developer Command Prompt at the repo root, compile `core/*.c` and `core/tests/test_*.c` with `/I core` (and `/I` the cJSON source folder for the weather and location tests), then run the executable. The tests use `cl /utf-8 /std:c11`.
- **Settings:** open http://127.0.0.1:8080/ while the simulator runs. For Home Assistant, use a long-lived access token (HA profile, Security), ideally from a non-admin user made for the clock.
- **Push a time:** `tools\ntp\send_ntp.ps1 -Time "2026-01-01 10:10:30"` sets the simulator clock. Without `-Time` it sends the current UTC time.

## Data sources and behavior

- **Time:** NTP reply on UDP 12300 (simulator) or from a real NTP server (ESP32, not yet written). Without a packet, the simulator uses the PC clock. Hands and rollers are driven by subjects, so the same values work on the ESP32.
- **Location:** ip-api.com `json` lookup (plain HTTP, free tier) at startup, retried on failure. Falls back to Goshen, VA (`core/location_config.h`). This sends the PC's public IP address to ip-api.com.
- **Forecast:** Open-Meteo `forecast` (current, daily, and hourly precipitation probability). No API key. Refreshed every 15 minutes; retried every 60 s on failure.
- **Historical average:** Open-Meteo `archive-api` for the same calendar day over the previous 10 years (mean, high, and low). Fetched once per day. The reply is about 92 KB, so the simulator buffer is 128 KB.
- **Moon:** computed from UTC time as the Moon's elongation from the Sun: the mean elongation plus Meeus's six largest periodic terms (Astronomical Algorithms, ch. 47-48). Within about half an hour of real new and full moons (tested against eclipses); a plain mean month was up to 16 hours off, which moved the terminator about 3 px near the quarters.

## UI and subject conventions

- Hand rotations are int subjects in tenths of a degree (0–3599): `subject_clock_hour_hand_rotation`, `subject_clock_minute_hand_rotation`, `subject_clock_second_hand_rotation`. 900 = 90°.
- Day and date are integer subjects used as roller indices: `subject_clock_day_index` (0 = MON) and `subject_clock_date_index` (0 = day 1). Rollers are bound with `bind_value`, not `selected="{...}"` — the latter generates invalid C. Both rollers are `clickable="false"`.
- Weather strings and images are subjects. Icon subjects hold image pointers and are bound with `lv_image_bind_src`. Chart subjects hold 24 space-separated values and are padded in `globals.xml` so the runtime text fits.
- LVGL string subjects truncate to the size of their initial value in `globals.xml`. When adding longer text, widen its placeholder.
- Degree signs must be in the font: `font_clock_mono_regular` has `symbols="°"`.
- The moon shadow is an `lv_image` at x=207, y=339, 62×62, on top of the 72×72 moon artwork. Its disc is the artwork's visible circle.
- Clock-face temperatures: without an indoor sensor, one centred outdoor label under the icon. With one (`subject_clock_indoor_visible` = 1), two rows: pine mark + outdoor (`subject_clock_weather_temperature`) and house mark + indoor (`subject_clock_indoor_temperature`, 14 px). Both rows use one colour per theme (near-black on light, gold on dark); the marks tell them apart. The marks are white PNGs tinted by `image_recolor` styles; they share a column at x=102 (pine y=266, house y=289, centred on the digits as measured in the simulator) and the numbers start at x=119. The weather icon sits at y=172.
- Hands: the hour, minute, and second hand images (`hour_hand_brass_175`, `minute_hand_brass_200`, `second_hand_dark_ruby_233`) with separate shadow images. Pivots are set in `clock_home.xml` so that `x + pivot_x` and `y + pivot_y` land on the dial centre (≈240, 240). The second hand is 17 px shorter than the original.

## Generated files and Git

- Ignored: `build/`, `preview-build/`, `preview-bin/`, `*_gen.c`, `*_gen.h`, and `*_data.c` (generated image and font data). Do not commit them.
- `clock_hands_2048/` and its zip files are the user's original hand art archives. They are intentionally not committed.
- Commit in logical groups (core, simulator, UI/assets) and push to `main`.

## Hardware

- **Final board:** [Makerfabs MaTouch ESP32-S3 Rotary IPS Display with Touch 2.1" ST7701](https://www.makerfabs.com/matouch-esp32-s3-rotary-ips-display-with-touch-2-1-st7701.html).
  - 2.1-inch round IPS, 480×480, ST7701S driver over an RGB565 parallel interface.
  - Capacitive touch. Retail listings give the controller as "CST8266"; confirm the part on the Makerfabs wiki before writing the touch driver.
  - ESP32-S3-WROOM-1-N16R8: 16 MB flash, 8 MB PSRAM.
  - Rotary encoder with push button, I2C and UART expansion connectors, USB-C 5 V power.
- **Interim dev board:** Waveshare ESP32-S3-Touch-LCD-1.85 (360×360 round, ST77916 over QSPI, CST816S touch, ESP32-S3R8 with 16 MB flash and 8 MB PSRAM). Use it for the board-independent firmware: Wi-Fi, SNTP and time zone, HTTP and the weather, location and moon services, NVS, and the task structure.
- **What the dev board cannot validate:** the 480×480 UI at full size, the RGB panel driver and its frame rate (PSRAM frame buffers, bounce buffers, PSRAM bandwidth while Wi-Fi is active), and the rotary encoder. These need the MaTouch board.
- **Board layer:** keep display, touch, backlight, and encoder setup behind a small `board_*` interface selected at build time, so moving from the dev board to the MaTouch replaces one file. The UI XML already targets 480×480 (`lvgl_ui_project/project.xml`).

## Decisions made

- The UI is authored in XML and the logic lives in portable C under `core/`. Simulator-only code is in `lvgl_ui_project/sim/` and is guarded for Windows where needed.
- The weather and location code runs on a worker thread so the LVGL thread never blocks on the network. Results are published with a flag and applied on the LVGL timer.
- Day and date rollers are display-only. The firmware owns those values.
- Hand angle math lives in `core/clock_time.c`, so the simulator and ESP32 compute identical values.
- Weather icons available in the UI: clear, partly cloudy, cloudy, rain, snow, storm. Fog maps to cloudy; drizzle and showers map to rain.

## Known gaps

- **Time zone:** the simulator uses the PC's own time zone (`clock_driver_init(NULL)`), so the hands and rollers follow the machine. The detected IANA zone from the IP lookup is stored but not used. The ESP32 still needs a configured POSIX zone or an IANA-to-POSIX table. `LOCATION_TZ` in `core/location_config.h` is only the fallback for that future use.
- **Clock-face weather icon:** the clock screen's 9 o'clock icon is still a fixed image; only the weather screen's icons are bound to the forecast.
- **Moon:** the simulator draws the shadow from the simulated time. The shadow's terminator has not been checked against an astronomical reference.
- **HTTP on non-Windows:** the simulator has no HTTP client off Windows, so weather, location and Home Assistant stay at defaults there.
- **Settings page access:** loopback only in the simulator. The ESP32 will serve it to the home network, which needs a decision on authentication first. Units are °F only.
- **ESP32:** no firmware yet. The core is written to port directly; the networking, NTP client, HTTP, and cJSON (available in ESP-IDF) still need implementing.
- **Validation:** the simulator's visual results have been checked by eye, not by automated screenshots. `lvglpro validate` and `screenshot` are not set up.

## Working conventions

1. Inspect the current XML, assets, and worktree before editing. User edits and regenerated files may exist.
2. Make focused changes; avoid reverting or staging unrelated generated or user-authored work.
3. For XML, check well-formedness at minimum, then regenerate and rebuild the simulator when the change needs it.
4. Visual alignment (hands, pivots, moon shadow, chart bars) needs a screenshot or a person looking at the simulator; coordinate arithmetic alone is not enough.
5. Keep the core free of sockets and LVGL, so the same files compile for the ESP32.

## Further documentation

See `smart-chronometer-docs/README.md` for the documentation index, especially `docs/PROJECT.md`, `docs/FEATURE_REQUIREMENTS.md`, `docs/SYSTEM_ARCHITECTURE.md`, `docs/UI_SPECIFICATION.md`, and `docs/ASSET_PIPELINE.md`.