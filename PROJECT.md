# Smart Chronometer — Project Context

## Project identity

- **Project name:** Smart Chronometer (the local repository folder is `DigitalClock`).
- **Purpose:** A watch-inspired information clock for an Elecrow 2.1-inch round ESP32-S3 display.
- **Visual direction:** A precision-instrument dial with chronograph and moon-phase influences. Evoke the genre without copying a specific commercial watch.
- **Repository:** <https://github.com/dpeart/Smart-Chronometer> (public; default branch `main`).
- **Status:** Early prototype. The LVGL Pro UI, assets, documentation, and desktop simulator are present; firmware and live service integrations remain in development.

## Product concept

The primary screen combines analog time and watch-style complications:

- Center: hour, minute, and second hands.
- 9 o’clock: weather icon and temperature.
- 3 o’clock: day and date rollers.
- 6 o’clock: moon-phase graphic and illumination.
- Upper dial: location label or branding.

Longer-term goals include NTP time synchronization, local timekeeping while offline, location-aware weather and sunrise/sunset, automatic day/night themes, and responsive touch interactions. These are goals, not a claim that all features are implemented.

## Repository map

- `lvgl_ui_project/` — LVGL Pro XML, globals, screens, reusable components/widgets, authored image assets, and UI-project CMake setup.
- `lvgl_vscode_project/` — CMake desktop simulator for LVGL, with a native Windows driver and SDL on Linux/macOS.
- `images/` — original design art and source asset collections.
- `smart-chronometer-docs/` — product vision, requirements, UI/system/software architecture, asset pipeline, and engineering notes.
- Root `README.md` — quick introduction and simulator build instructions.

The LVGL UI is authored in XML, chiefly `lvgl_ui_project/globals.xml` and `lvgl_ui_project/screens/`. Use the LVGL Pro Editor/CLI to export and compile UI code; do not hand-edit generated C. `lvgl_ui_project/AGENTS.md` documents project-specific XML rules and validation. The CLI requires its configured token; if unavailable, do not claim CLI validation was run.

## Clock hand implementation notes

- The active hand source paths are declared in `lvgl_ui_project/globals.xml` under image data names `clock_hour_hand`, `clock_minute_hand`, and `clock_second_hand`.
- Current active art: `images/hour_hand_brass_175.png` (23×175), `images/minute_hand_brass_200.png` (12×200), and `images/second_hand_dark_ruby_233.png` (11×233), relative to `lvgl_ui_project/`. Shadow assets have corresponding dimensions and separate image names.
- Rotation is subject-bound in `globals.xml`: `subject_clock_hour_hand_rotation`, `subject_clock_minute_hand_rotation`, and `subject_clock_second_hand_rotation`. LVGL rotation values are tenths of a degree; 900 = 90°.
- Hand positions, sizes, and pivots are set on each `<lv_image>` in `lvgl_ui_project/screens/clock_home.xml`. Keep the **screen-space pivot point** consistent across hands: image `x + pivot_x` and `y + pivot_y` should land on the dial pin at approximately `(240, 240)`.
- Current authored screen values should be checked in the XML before further edits; the hand assets and pivots have been iterated manually. The second-hand artwork was shortened by 17 px from the preceding 250 px image. The user considers the minute and second pivots good and has been refining the hour pivot. Do not adjust the other hand pivots unless requested.
- Hand shadows are separate layers/assets. The user has previously requested that shadow behavior be ignored while focusing on hand pivots; clarify before changing shadows as part of a pivot fix.
- Keep source and processed image assets distinct. Do not overwrite user-supplied source artwork when generating resized/exported variants.

## Visual design references

- Dial canvas: dark `#090B0F`; light `#F3EBDD`.
- The bezel and numeral art use nuanced, shaded champagne/brass tones, not one flat “gold.” Approximate sampled mids/highlights/shadows from face images: `#A08058`, `#D0B888`–`#E0C8A0`, and `#786040`–`#605030`.
- Existing shared accents include `#D5AE62` (dark-theme gold/accent), `#C49A50` (light-theme border accent), `#D8DCE2` (lume), and `#292A2B` (light-theme text). Check current `globals.xml` for authoritative values.
- Prefer restrained, legible complications and strong contrast on both themes. Preserve the dial art’s shaded metallic look when creating hands.

## Working and validation conventions

1. Inspect the current XML, assets, and worktree before editing. User edits and regenerated files may exist.
2. Make focused changes; avoid reverting or staging unrelated generated or user-authored work.
3. For LVGL Pro XML, validate XML well-formedness at minimum. Prefer `lvglpro validate .`, then regenerate/build/screenshot when the CLI is installed and authenticated.
4. Screenshots are needed to confirm optical hand/pivot alignment; coordinate arithmetic alone does not establish visual correctness.
5. The root `.gitignore` excludes build/preview output directories and `*_gen.c` / `*_gen.h`. Generated files are not the source of truth. Check the current ignore rules before adding files.
6. Simulator setup and platform prerequisites are in `lvgl_vscode_project/README.md`; run CMake from that project directory as documented in the root README.

## Product principles

- Keep timekeeping useful offline after synchronization.
- Keep network work out of the LVGL/UI thread.
- Favor glanceable, restrained presentation over text-heavy layouts.
- Separate hardware, UI, and domain logic as implementation grows.
- Treat rendered UI and the XML project as the visual source of truth; do not hand-edit generated UI output.

## Further documentation

See `smart-chronometer-docs/README.md` for the documentation index, especially `docs/PROJECT.md`, `docs/FEATURE_REQUIREMENTS.md`, `docs/SYSTEM_ARCHITECTURE.md`, `docs/UI_SPECIFICATION.md`, and `docs/ASSET_PIPELINE.md`.
