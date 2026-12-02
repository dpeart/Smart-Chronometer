# Engineering Decisions

Use this file as an append-only decision log. Replace unresolved entries only when evidence is available.

## Decision Template

```text
### ADR-XXX: Short title

Status: Proposed | Accepted | Superseded
Date: YYYY-MM-DD

Context:

Decision:

Consequences:

Evidence or references:
```

## ADR-001: ESP-IDF and EEZ/LVGL Stack

Status: Proposed

Context:

The project is intended to evaluate AI-assisted development of a complete embedded UI while retaining a visual UI authoring environment.

Decision:

Use ESP-IDF for firmware, LVGL 9 for graphics, and EEZ Studio as the visual source of truth. Confirm exact compatible versions after the vendor board example and EEZ export are tested together.

Consequences:

- Generated EEZ code must be isolated from custom application logic.
- Version selection cannot be finalized from assumptions.
- Board bring-up precedes full UI integration.

## ADR-002: Provider-Independent Weather Model

Status: Accepted

Context:

Weather providers use different condition codes and response shapes.

Decision:

Normalize provider responses inside `weather_service` before publishing state to the application and UI.

Consequences:

- The UI does not depend on a specific provider.
- Parser fixtures and mapping tests are required.

## ADR-003: Reproducible Asset Geometry

Status: Accepted

Context:

Clock-hand orientation and pivots are easy to misalign and difficult to maintain when values are copied manually.

Decision:

Generate normalized hand assets and machine-readable pivot metadata from a versioned desktop pipeline. Require review when confidence is low.

Consequences:

- Source assets remain unchanged.
- Pivot values have traceable provenance.
- Visual validation is part of asset acceptance.

## Open Decisions

- Exact Elecrow board model and hardware revision
- Native display resolution and color format
- Display and touch controller models
- ESP-IDF version
- LVGL version compatible with the board example and EEZ export
- Weather provider
- Timezone configuration method
- Moon rendering technique
- EEZ MCP implementation, if any
- Enclosure orientation and optical center calibration
