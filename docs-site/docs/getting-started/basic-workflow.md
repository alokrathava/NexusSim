---
id: basic-workflow
title: Basic Workflow
sidebar_label: Basic Workflow
---

# Basic Workflow

The NexusSim workflow follows this pattern for any hardware project:

```
Create project
→ Add hardware components (pending UI editing)
→ Wire components (pending UI editing)
→ Arrange physically
→ Validate (Problems Panel)
→ Simulate (Runtime Simulation)
→ Review diagnostics
→ Fix issues
→ Export / document
```

---

## Day-to-Day Workflow

### 1. Open a project

Click **Open Project** or select from recent projects if available.

### 2. Check Problems Panel first

The Problems Panel summarizes the current state of the project:
- Are there electrical errors?
- Are there physical layout warnings?
- Are there firmware binding issues?

Start each session by reviewing the Problems Panel.

### 3. Review diagram views

Open the relevant diagram views depending on what you're working on:

| Working on... | Open this view |
|---|---|
| Component connections | Hardware Topology |
| Specific wire connections | Wiring Diagram |
| Circuit documentation | Schematic Diagram |
| Physical placement | Physical Layout |
| Network/communication | Network Topology |
| Live simulation | Runtime Simulation |

### 4. Make changes

Currently, project files are edited directly in the text editor (Project Explorer → click file). UI canvas editing for hardware graph is pending daemon integration.

### 5. Re-validate

After making changes, the Problems Panel auto-refreshes when the project files change.

You can also manually trigger validation with the **Validate** button in the toolbar.

### 6. Run simulation

Use the Runtime Simulation view to verify hardware behavior before committing to physical hardware.

### 7. Save

NexusSim projects are saved to disk automatically when created. Changes to project JSON files are saved when you edit them in the text editor.

---

## Common Validation Failures

### Electrical: Voltage mismatch

```
Warning: HC-SR04 ECHO outputs 5V but ESP32 GPIO 18 is 3.3V tolerant.
Reason: Direct connection may damage the ESP32 GPIO input.
Suggested fix: Add a voltage divider or logic level shifter.
```

**Fix:** Add a voltage divider (two resistors) between HC-SR04 ECHO and the ESP32 GPIO pin. Update `hardware/schematic.json` to reflect the new component.

### Physical: Battery placement too high

```
Warning: Battery is placed in the Compute layer.
Reason: High center of gravity increases tip risk.
Suggested fix: Move battery to Base or Power layer.
```

**Fix:** Update `physical/physical-layout.json` to move the battery placement to `base` or `power` layer.

### Physical: Sensor FOV blocked

```
Warning: HC-SR04 faces internal — direction may be obstructed.
Reason: Ultrasonic sensor should face outward (front/side zone).
Suggested fix: Move sensor to front zone.
```

**Fix:** Update the sensor zone in `physical/physical-layout.json` to `front`.

---

## Understanding Pending States

When a panel shows a pending state, the underlying data is not yet available through the daemon:

| Message | Meaning |
|---|---|
| "No project open" | Open a project first |
| "Loading..." | Daemon command running |
| "Component registry unavailable" | Daemon not running or command not JSON-native yet |
| "Pending daemon JSON support" | Command exists but not yet JSON-native |
| "Pending implementation" | Feature planned but not built yet |

These are honest states. NexusSim never shows fake data to fill a panel.

---

## Exporting Results

To export a project archive:

```bash
nexussim_daemon export-project --project /path/to/project --output project.nxs
```

To export diagnostics:

```bash
nexussim_daemon export-diagnostics --project /path/to/project --output diagnostics.json
```

UI export buttons are pending implementation.
