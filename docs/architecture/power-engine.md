# PowerEngine Architecture

## Overview

The PowerEngine analyses project power architecture: voltage rails, regulators,
batteries, current draw, peak load, brownout risk, motor surge, battery runtime,
and power-related diagnostics.

It is a C++ engine in `daemon/src/power/` and belongs to the core engine layer.
No UI logic lives here. Output is structured diagnostics consumed by the
DiagnosticsEngine and the Problems Panel.

## Architecture Position

```mermaid
flowchart TD
    PROJECT[ProjectEngine]
    REGISTRY[ComponentRegistryEngine]
    ELECTRICAL[ElectricalEngine\nschematic.json]
    POWER[PowerEngine]
    PHYSICAL[PhysicalLayoutEngine - Future]
    DIAGNOSTICS[DiagnosticsEngine]
    REPORT[Power Report]

    PROJECT --> POWER
    REGISTRY --> POWER
    ELECTRICAL --> POWER
    POWER --> PHYSICAL
    POWER --> DIAGNOSTICS
    POWER --> REPORT
```

## Internal Components

```mermaid
flowchart LR
    SCHEMA[hardware/schematic.json] --> GRAPH[PowerGraph]
    REGISTRY[ComponentRegistryEngine] --> GRAPH
    GRAPH --> ANALYZER[PowerAnalyzer]
    GRAPH --> VALIDATOR[PowerValidator]
    ANALYZER --> ENGINE[PowerEngine]
    VALIDATOR --> ENGINE
    ENGINE --> REPORT[PowerReport]
    ENGINE --> DIAGS[PowerValidationResult]
```

## File Layout

```
daemon/
  include/nexussim/power/
    PowerTypes.hpp      — structs: PowerSource, VoltageRail, PowerConsumer,
                          Regulator, BatteryProfile, PowerDiagnostic,
                          PowerReport, PowerAnalysisResult, PowerLoadResult,
                          PowerValidationResult
    PowerGraph.hpp      — builds in-memory power graph from schematic + registry
    PowerAnalyzer.hpp   — computes typical/peak current and runtime estimate
    PowerValidator.hpp  — 10 validation rules → PowerDiagnostic list
    PowerEngine.hpp     — public API: loadProject, analyze, validate, generateReport

  src/power/
    PowerGraph.cpp
    PowerAnalyzer.cpp
    PowerValidator.cpp
    PowerEngine.cpp

  tests/
    power_engine_tests.cpp  — 13 self-contained tests against real temp dirs
```

## Public API

```cpp
class PowerEngine {
public:
    PowerLoadResult     loadProject(const std::filesystem::path& projectRoot);
    PowerAnalysisResult analyze();
    PowerValidationResult validate();
    PowerReport         generateReport() const;
};
```

### Usage

```cpp
nexussim::power::PowerEngine engine(&registryEngine);
engine.loadProject("/path/to/project");
const auto analysis = engine.analyze();
const auto vr       = engine.validate();
const auto report   = engine.generateReport();
```

## Power Graph Construction

`PowerGraph::load()` reads `hardware/schematic.json` via `SchematicStore`
then classifies each component instance by looking it up in the registry:

| Classification  | Trigger (category or tag)                               |
| --------------- | ------------------------------------------------------- |
| Battery source  | category "battery" OR tag "battery"/"power-source"      |
| Buck regulator  | category "buck"/"boost" OR tag "buck"/"buck-converter"  |
| Linear reg      | category "regulator" OR tag "regulator"/"linear-regulator" |
| Motor consumer  | category "motor" OR tag "motor"/"dc-motor"/"servo"      |
| MCU consumer    | category "microcontroller"/"mcu" OR tag "esp32"/"mcu"   |
| SBC consumer    | category "sbc"/"linux"/"raspberry" OR tag "sbc"/etc.    |
| Motor driver    | category "motordriver" OR tag "motor-driver"/"h-bridge" |
| Generic consumer| everything else                                         |

Each battery creates a raw voltage rail at its nominal voltage.
Each regulator creates a voltage rail at its `operatingVoltage` (= output voltage).

> **MVP limitation**: regulator `inputVoltage` is not derivable from the
> component schema alone. It is left as `0.0` until topology wiring is read.

> **Battery capacity**: the component `electrical.powerConsumption` field is
> repurposed as capacity in mAh for battery components.

## Validation Rules

| Code                         | Severity | Trigger                                                   |
| ---------------------------- | -------- | --------------------------------------------------------- |
| `POWER_MISSING_SOURCE`       | Error    | Consumers exist but no power source is defined            |
| `POWER_RAIL_OVERLOAD`        | Error/Warn | Peak draw > rail capacity (Error) or > 90% (Warning)   |
| `POWER_VOLTAGE_MISMATCH`     | Warning  | Consumer operating voltage has no matching rail           |
| `POWER_BROWNOUT_RISK`        | Error/Warn | Peak draw > battery max discharge (Error) or > 80% (Warn) |
| `POWER_MOTOR_SURGE_RISK`     | Warning  | Any motor component (stall current risk)                  |
| `POWER_MISSING_REGULATOR`    | Warning  | Consumer voltage not provided by source or any regulator  |
| `POWER_INSUFFICIENT_BATTERY` | Warning  | No capacity metadata, or estimated runtime < 20 min       |
| `POWER_MCU_PIN_OVERLOAD`     | Warning  | Motors + MCU/SBC present, no motor driver found           |
| `POWER_COMMON_GROUND_MISSING`| Error    | Schematic has nets but no ground-type net                 |
| `POWER_UNKNOWN_METADATA`     | Warning  | Component instance not found in registry                  |

## CLI Commands

```bash
nexussim_daemon analyze-power  <project-path> [--registry <path>]
nexussim_daemon validate-power <project-path> [--registry <path>]
nexussim_daemon power-report   <project-path> [--registry <path>]
```

## Analysis Formulas

```
typicalCurrentA = sum(consumer.typicalCurrentA for each consumer)
peakCurrentA    = sum(consumer.peakCurrentA for each consumer)

estimatedRuntimeMinutes = (bestBatteryCapacityMah / 1000.0 / typicalCurrentA) * 60
```

Runtime is `-1` if there is no battery with capacity data, or if total typical
current is zero.

## Known Limitations

- Regulator input voltage is not tracked (circuit topology not yet wired through).
- Rail-to-consumer assignment is global, not topology-aware.
  True per-rail load balancing requires explicit power-rail wiring in the schematic.
- `electrical.powerConsumption` is repurposed for battery capacity in mAh.
  A dedicated battery schema field should be added in a future schema revision.
- Motor surge peak is taken directly from component metadata; actual stall current
  depends on coil resistance and supply voltage, which requires a dynamic model.

## Recommended Next Engine

**PhysicalLayoutEngine** — validates 2D component placement, zone assignment,
sensor field-of-view, fan airflow, cable routing, and center-of-gravity.
