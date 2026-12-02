To build this screen cleanly in **EEZ Studio** for an **ESP32-S3 (480×480 round display)**, organize the UI around **transparent Flex containers** rather than absolute pixel guessing wherever possible, while respecting the inscribed circular geometry (`center = (240, 240)`, `radius = 240`).

---

### 1. Screen & Geometry Setup in EEZ Studio

* **Canvas Size:** Set screen resolution to `480 × 480`.
* **Circular Safe-Zone Overlay (Design Aid):** During layout in EEZ Studio, drop a temporary `480 × 480` `Panel` with `Border Radius = 240`, `Bg Opacity = 0`, and `Border Width = 2` (bright magenta) at `(0, 0)` and lock it. Delete or hide it before exporting—it guarantees none of your top/bottom widgets clip against the physical round bezel.
* **Screen Background (`scr_main`):**
* **Bg Color:** `#141920` (deep slate-charcoal).
* **Flags:** Disable `SCROLLABLE` on `scr_main` and all containers so rotary encoder inputs never accidentally scroll the canvas.



---

### 2. Widget Hierarchy & Exact Coordinates

Build the screen in four vertical bands from top to bottom:

```text
scr_main (480x480, bg #141920, non-scrollable)
├── cont_top_arc (x: 80, y: 24, w: 320, h: 48)
│   ├── lbl_location ("NEW YORK")
│   └── lbl_hist_delta ("+4° vs Avg")
├── cont_hero (x: 45, y: 80, w: 390, h: 125)
│   ├── img_hero_icon (100x100)
│   └── cont_hero_text (Flex Column)
│       ├── lbl_temp_now ("72°")
│       ├── lbl_condition ("Partly Cloudy")
│       └── lbl_sub_metrics ("Feels 70° • 45% RH • 8 mph")
├── cont_forecast_row (x: 26, y: 215, w: 428, h: 155, Flex Row)
│   ├── panel_day_0 ("TODAY")
│   ├── panel_day_1 ("MON")
│   ├── panel_day_2 ("TUE" — Focused state)
│   └── panel_day_3 ("WED")
└── cont_bottom_summary (x: 65, y: 382, w: 350, h: 42)
    └── lbl_day_summary ("Tue: 40% rain afternoon, Wind 14 mph")

```

---

### 3. Band-by-Band EEZ Studio Component Details

#### Band 1: Top Header (`cont_top_arc`)

At `y = 24`, the circular chord width is roughly `305px`, so keeping the container `320 × 48` fits comfortably with rounded pill styling.

* **Container Style:** `Bg Color: #1E2530`, `Bg Opa: 180`, `Radius: 24`, `Border Width: 1`, `Border Color: #2E3746`, `Layout: Flex (Row, Space Between, Align Center)`, `Padding Left/Right: 20px`.
* **Note on Curved Text:** Standard LVGL v8/v9 labels do not curve along an arc natively without custom canvas rotation. A centered rounded header pill (`320 × 48`) looks crisp on a round screen and stays 100% native in EEZ Studio.
* **Child 1 (`lbl_location`):** `Montserrat 16 Bold`, `#FFFFFF`, uppercase (`NEW YORK`).
* **Child 2 (`lbl_hist_delta`):** `Montserrat 16 Medium`, `#E69D45` (warm amber when above average; switch dynamically in C code to `#56B4E9` cool blue when below average).

#### Band 2: Current Weather Hero (`cont_hero`)

* **Container Style:** Transparent (`Bg Opa: 0`, `Border Width: 0`), `Layout: Flex (Row, Center, Align Center)`, `Column Gap: 18px`.
* **Child 1 (`img_hero_icon`):** `100 × 100` `Image` widget. Import pre-rendered anti-aliased PNG assets (with alpha channel) into EEZ Studio's **Images** tab (e.g., `ic_sunny_100`, `ic_partly_cloudy_100`, `ic_rain_100`, `ic_night_clear_100`).
* **Child 2 (`cont_hero_text`):** Transparent `Panel`, `Layout: Flex (Column, Start, Align Start)`, `Row Gap: 2px`:
* `lbl_temp_now`: `Montserrat 56` or `64 Bold` (enable custom font size in EEZ Studio **Fonts**), `#FFFFFF`, text `"72°"`.
* `lbl_condition`: `Montserrat 20 SemiBold`, `#E2E8F0`, text `"Partly Cloudy"`.
* `lbl_sub_metrics`: `Montserrat 14 Regular`, `#94A3B8`, text `"Feels 70° • 45% RH • 8 mph"`.



#### Band 3: 4-Day Forecast Cards (`cont_forecast_row`)

At `y = 215` to `370`, you are right across the equator of the circle (`width = 480px`), giving you plenty of horizontal room for four cards.

* **Row Container (`cont_forecast_row`):** `x: 26, y: 215, w: 428, h: 155`, transparent background, `Layout: Flex (Row, Space Between, Align Center)`.
* **Card Geometry (`panel_day_0` through `panel_day_3`):**
* **Size:** `Width: 100px`, `Height: 150px` (`4 × 100px + 3 × 9px gap = 427px`).
* **Layout:** `Flex (Column, Space Between, Align Center)`, `Padding Top/Bottom: 12px`, `Padding Left/Right: 6px`.
* **Default Style (`LV_STATE_DEFAULT`):**
* `Bg Color: #1E2530`
* `Bg Opa: 230`
* `Radius: 18`
* `Border Width: 1`
* `Border Color: #2D3748`
* `Shadow Width: 0`


* **Focused Style (`LV_STATE_FOCUSED` — Rotary Encoder Highlight):**
* `Bg Color: #252E3C`
* `Border Width: 2`
* `Border Color: #F59E0B` (warm amber/gold ring)
* `Shadow Width: 18`
* `Shadow Spread: 2`
* `Shadow Color: #F59E0B`
* `Shadow Opa: 110` (creates the soft outer glow around the active card)




* **Inside Each Day Card (4 Children, Top to Bottom):**
1. `lbl_day_name`: `Montserrat 15 Bold`, `#F8FAFC` (`TODAY`, `MON`, `TUE`, `WED`).
2. `img_day_icon`: `42 × 42` `Image` widget (smaller versions of your WMO icon set).
3. `lbl_day_hi_lo`: `Montserrat 15 SemiBold`, `#FFFFFF` for high and `#94A3B8` for low (enable `Recolor` on the label in EEZ Studio and set text to `"75° #94A3B8 /65°#"` so both temperatures sit in a single centered label).
4. `bar_precip`: `lv_bar` widget (`Width: 64px`, `Height: 6px`, `Min: 0`, `Max: 100`):
* **Main Part (`LV_PART_MAIN`):** `Bg Color: #0F172A`, `Radius: 3`.
* **Indicator Part (`LV_PART_INDICATOR`):** `Bg Color: #60A5FA` (sky blue), `Radius: 3`.





#### Band 4: Bottom Summary Pill (`cont_bottom_summary`)

At `y = 382`, the circular chord is ~`385px` wide, so a `350 × 40` pill sits safely inside the bottom curve with ~18px of margin on both sides.

* **Container Style:** `Bg Color: #1E2530`, `Bg Opa: 220`, `Radius: 20`, `Border Width: 1`, `Border Color: #2E3746`, `Layout: Flex (Row, Center, Align Center)`.
* **Child (`lbl_day_summary`):** `Montserrat 14 Medium`, `#CBD5E1`, `Long Mode: SCROLL_CIRCULAR` (auto-scrolls smoothly if a forecast summary string ever runs long).

---

### 4. EEZ Studio Workflow & Rotary Encoder Wiring

1. **Use EEZ Studio User Widgets (Components):** Instead of styling 4 day cards by hand, create a single **User Widget** called `DayCard` in EEZ Studio with custom properties (`day_name`, `icon_src`, `temp_text`, `precip_val`). Drop 4 instances into `cont_forecast_row`—any style tweak to `DayCard` updates all four cards at once.
2. **LVGL Input Group for the Rotary Encoder:**
* Create an `lv_group_t *g = lv_group_create();` in your C++ initialization code and attach your encoder `lv_indev_t` to it (`lv_indev_set_group(encoder_indev, g)`).
* Add only the 4 day cards (`panel_day_0` .. `panel_day_3`) to `g` via `lv_group_add_obj(g, card)`.
* Turning the encoder automatically moves `LV_STATE_FOCUSED` (and its amber glow) from card to card.
* Attach an `LV_EVENT_FOCUSED` callback to each card to update `lbl_day_summary` at the bottom immediately as you turn the knob, and an `LV_EVENT_CLICKED` callback to load **Screen 2 (`scr_day_detail`)** for that day's index (`0..3`).


3. **Asset Color Format:** In EEZ Studio's image converter settings, export weather icons as **`CF_TRUE_COLOR_ALPHA` (RGB565A8)** in LVGL v8 (or `ARGB8888`/`RGB565A8` in LVGL v9) so the sun glow and cloud edges blend smoothly over the `#141920` background without jagged halos.