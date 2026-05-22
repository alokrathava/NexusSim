---
id: problems-panel
title: Problems Panel
---

# Problems Panel

The Problems Panel aggregates all diagnostics from the C++ engine stack: electrical, power, thermal, physical layout, firmware, network, and simulation.

---

## Data Source

The Problems Panel is driven by **real daemon data**:

```
validate-all --json → DiagnosticsEngine → diagnostics-summary --json
```

The daemon aggregates results from all engines, ranks by severity, and returns a structured JSON list.

---

## Diagnostic Structure

Each problem includes:

| Field | Example |
|---|---|
| `severity` | `error`, `warning`, `info`, `hint` |
| `category` | `electrical`, `power`, `thermal`, `physical_layout`, `firmware`, `safety` |
| `message` | "HC-SR04 ECHO outputs 5V but ESP32 GPIO 18 is 3.3V tolerant." |
| `reason` | "Direct connection may damage the ESP32 input pin." |
| `suggestedFix` | "Add a voltage divider or logic level shifter." |
| `affectedItems` | `["hcsr04_1", "esp32_1"]` |
| `ruleId` | `"electrical.logic_voltage_mismatch"` |

---

## Severity Levels

| Severity | Meaning |
|---|---|
| `fatal` | Blocks simulation or deployment |
| `error` | Must be fixed before delivery |
| `warning` | Should be addressed |
| `info` | Informational |
| `hint` | Suggestion / best practice |

---

## Toolbar Controls

- Filter by severity (Errors / Warnings / Info / Hints)
- Search by keyword
- Re-validate button (triggers `validate-all`)
- Export diagnostics to JSON

---

## Live Validation

`useLiveValidation(activeProjectPath)` runs a `diagnostics-summary` call every 30 seconds when a project is open. The count shown in the status bar reflects real daemon data.

Full `validate-all` is triggered manually via the **Validate** button in the toolbar or **Run > Validate Project** from the menu.
