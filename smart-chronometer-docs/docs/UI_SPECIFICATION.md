# UI Specification

## Canvas

Use the exact native resolution and color format of the selected Elecrow 2.1-inch board configuration. Do not assume 466 x 466 until confirmed from the board documentation and working example.

All critical content must fit inside a circular safe area. Corners of the rectangular LVGL canvas are considered invisible or unusable.

## Coordinate System

- Dial center is derived from the actual display canvas and may be refined by optical calibration.
- All widget positions should be defined relative to named anchors where EEZ permits.
- Subdial center locations are specified as normalized coordinates so they can be adjusted without redesigning individual assets.

Initial normalized anchors:

- Main center: `(0.50W, 0.50H)`
- Weather center: approximately `(0.28W, 0.50H)`
- Date center: approximately `(0.72W, 0.50H)`
- Moon center: approximately `(0.50W, 0.72H)`

These are starting values, not final optical positions.

## Layer Order

1. Theme background/dial texture
2. Minute tracks and applied indices
3. Subdial backgrounds and rings
4. Complication graphics and labels
5. Hour hand
6. Minute hand
7. Second hand
8. Center cap
9. Temporary status and interaction overlays

## Main Analog Time

- Hour and minute hands must remain legible over every subdial.
- Second hand may use an accent color.
- All three hand image widgets must share the main dial pivot in screen coordinates.
- Each hand asset has its own internal pivot from generated metadata.
- At zero degrees, every hand must point exactly to 12 o'clock.
- Test render: 10:10:30 plus a midnight/alignment render at 12:00:00.

## Weather Subdial at 9 O'Clock

Primary display:

- Condition icon centered in the subdial
- Temperature overlaid in a compact, high-contrast style
- Optional small unit mark

Rules:

- Do not use emoji in the production UI.
- Icons must share a consistent stroke, shading, size, and visual center.
- Temperature remains readable over bright and dark icon regions.
- Unknown or stale data has a deliberate state, never a blank label.

Future touch cycle:

- Temperature
- Humidity
- Wind
- Pressure

## Date Subdial at 3 O'Clock

Primary display:

- Abbreviated weekday
- Large numeric day
- Optional abbreviated month

The numeric day should be the visual focus. Text must remain readable when the minute or second hand crosses the subdial.

## Moon Phase at 6 O'Clock

- Present the moon inside a watch-like aperture or recessed subdial.
- Use actual illumination geometry or a sufficiently fine frame set.
- Distinguish waxing from waning.
- Avoid a cartoon emoji appearance.
- The lunar graphic should remain visible in both day and night themes.

## Location and Branding

Upper dial text may include a location label such as `GOSHEN, VA` or custom branding. Avoid crowding the 12 o'clock marker. Coordinates may be available in a secondary view rather than permanently displayed.

## Themes

### Day Theme

Suggested direction:

- Light, silver, blue, or restrained textured dial
- Dark high-contrast hands and markings
- Natural weather icon colors
- Muted moon aperture

### Night Theme

Suggested direction:

- Deep navy or charcoal dial
- Lume-inspired markers and hands
- Reduced backlight
- Cooler weather palette
- Bright but non-glaring moon

## Transitions

- Theme change: short cross-fade or coordinated color transition
- Weather change: cross-fade without moving the subdial
- Date rollover: brief wheel or vertical transition
- No continuous decorative animation that competes with the hands

## Accessibility and Readability

- Avoid relying on color alone to communicate stale or offline state.
- Verify contrast at actual physical size and brightness.
- Keep small labels optional.
- Test legibility from typical desk distance.
- Provide a high-contrast theme if artistic textures reduce readability.
