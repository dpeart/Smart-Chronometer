# MCP and AI Development Setup

## Objective

Use Claude Code or Cursor as the coordinating agent for repository changes while specialized tools handle EEZ editing, filesystem access, source control, image analysis, builds, and visual testing.

Because community MCP servers change over time, verify each server's repository, maintenance status, permissions, and installation instructions before adoption. Pin versions or commits after selecting the stack.

## Required Capabilities

### Repository and Filesystem Access

The agent must be able to:

- Read and write files inside this repository
- Create directories and generated assets
- Run approved local commands
- Restrict access to the project workspace

Prefer the IDE/agent's built-in workspace tools when they provide these capabilities. Do not install redundant servers without a reason.

### Git Operations

The agent should be able to:

- Inspect diffs
- Create scoped commits
- Restore known-good revisions
- Work on feature branches

Human review remains required before pushing or merging.

### EEZ Studio Integration

Desired EEZ capabilities:

- Open and modify the `.eez-project`
- Create and arrange widgets
- Configure styles, actions, and variables
- Generate LVGL source
- Launch or control the simulator
- Capture rendered output

If no reliable EEZ MCP server supports a required action, use a documented CLI or file-editing workflow rather than pretending the action succeeded.

### Image Processing

The agent needs a tool path capable of running reproducible scripts using OpenCV, Pillow, ImageMagick, or equivalent local tooling. A dedicated MCP server is optional if Claude Code or Cursor can execute the repository's scripts directly.

The implementation belongs in `tools/asset_pipeline/` so it can be run outside any specific AI client.

### Browser or Simulator Automation

Use browser automation only if the EEZ simulator or preview is accessible through a compatible browser surface. For a native simulator, prefer screenshot commands or automation supported by EEZ and the operating system.

### Documentation Lookup

Use official documentation sources for ESP-IDF, LVGL, EEZ Studio, and the selected Elecrow board. Record relevant versions in the repository.

## Security Rules

- Limit filesystem tools to the project directory.
- Do not give an MCP server unrestricted home-directory access.
- Review third-party server code and package ownership.
- Do not store weather API keys, Wi-Fi credentials, or tokens in prompts or committed files.
- Use environment variables, ignored local configuration, or secure IDE secret facilities.
- Require confirmation for destructive shell and Git operations.
- Treat downloaded images and project files as untrusted inputs.

## Suggested Configuration Sequence

1. Install and validate ESP-IDF independently.
2. Build the vendor's board example.
3. Install EEZ Studio and confirm a minimal LVGL export.
4. Install Claude Code or Cursor.
5. Enable workspace filesystem and terminal access.
6. Add one EEZ integration at a time and test on a throwaway project.
7. Add image-pipeline execution.
8. Add simulator screenshot capture.
9. Commit a known-good baseline before autonomous edits.

## Agent Operating Rules

- Read the repository documentation before modifying code.
- Make one coherent change per commit.
- Never hand-edit generated EEZ files unless explicitly permitted.
- Run formatting, build, tests, and visual checks after relevant changes.
- Record assumptions and unresolved hardware details.
- Stop and request review when image-pivot confidence is low.
- Do not claim hardware verification from simulator results.
