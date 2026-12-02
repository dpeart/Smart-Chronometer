# Asset Processing Pipeline

## Purpose

The asset pipeline prepares dial, hand, weather, moon, and theme images for repeatable use in EEZ Studio and LVGL. It must remove manual guessing from hand orientation and pivot placement.

## Input Layout

```text
assets/source/
├── dial/
├── hands/
├── moon/
├── weather/
└── themes/
```

Processed assets are written to a separate generated directory. Source images must never be overwritten.

## Required Processing for Clock Hands

For each hand image:

1. Load the image with alpha preserved.
2. Remove fully transparent outer margins for analysis.
3. Identify the dominant hand axis and candidate rotation-center region.
4. Determine which end is the pointer and which end is the counterweight.
5. Rotate the artwork so the pointer faces 12 o'clock at zero degrees.
6. Preserve or add transparent padding so rotation does not clip.
7. Calculate the pivot in final output-image coordinates.
8. Export a lossless PNG using the required color/alpha format.
9. Record all transformations and confidence values in metadata.
10. Produce a diagnostic preview with the pivot and centerline marked.

AI or computer-vision detection must not silently guess when confidence is low. It should emit a review-required result and allow a human override.

## Pivot Detection Strategy

Automatic detection may use:

- Alpha-mask bounding box
- Principal component analysis for the long axis
- Symmetry and width-profile analysis
- Candidate circular hub detection
- User-provided approximate pivot hint
- Comparison against a rendered 12 o'clock validation image

The final pivot is expressed in pixels relative to the processed image's upper-left corner.

## Orientation Convention

- Processed hand artwork points upward at zero degrees.
- Positive rotation follows the LVGL convention used by the project.
- Any source rotation correction is recorded in metadata.
- Device code must not compensate for unknown asset orientation.

## Metadata Schema

Example `assets.generated.json`:

```json
{
  "schemaVersion": 1,
  "dial": {
    "file": "dial/main_dial.png",
    "center": { "x": 233.0, "y": 233.0 }
  },
  "hands": {
    "hour": {
      "file": "hands/hour.png",
      "width": 80,
      "height": 240,
      "pivot": { "x": 40.0, "y": 190.0 },
      "sourceRotationDegrees": -2.3,
      "confidence": 0.94,
      "reviewRequired": false
    }
  }
}
```

Values above are examples only and must not be copied as actual geometry.

## Weather Assets

- Use a single coherent icon family.
- Normalize canvas dimensions and optical centering.
- Produce day and night variants only when needed.
- Map provider-specific condition codes to the project's normalized weather enum.
- Include an unknown/offline asset.

## Moon Assets

Preferred implementation options:

1. Moon texture plus runtime illumination mask
2. Pre-rendered frame sequence with enough frames for a smooth monthly progression
3. Shader/canvas method only if supported and performant on the target

The pipeline should create deterministic preview frames for new moon, first quarter, full moon, and last quarter.

## Validation Outputs

For every pipeline run, generate:

- Metadata JSON
- Processed PNG assets
- Hand diagnostic images
- Contact sheet of weather icons
- Moon-phase test strip
- A report listing dimensions, alpha mode, pivot, rotation correction, confidence, and warnings

## Acceptance Tests

- At 12:00:00, all hands point to the 12 o'clock marker.
- At 3:00:00, the hour hand points to 3 and the others point to 12.
- At 6:30:00, the hour hand is halfway between 6 and 7.
- No hand clips at any rotation angle.
- The pivot remains visually fixed during a full rotation.
- Weather icons are optically centered and similarly scaled.
