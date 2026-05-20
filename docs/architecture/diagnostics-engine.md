# DiagnosticsEngine Architecture

## Overview

The DiagnosticsEngine is the central aggregator for all problems generated across
the NexusSim engine stack. It normalizes, deduplicates, prioritizes, persists, and
exports structured diagnostics that the Problems Panel consumes.

No engine should surface raw strings to the UI. Every problem goes through the
DiagnosticsEngine so that severity, category, source, and suggested fix are
consistently structured and available to the frontend.

## Architecture Position

```mermaid
flowchart TD
    PROJECT[ProjectEngine]
    REGISTRY[ComponentRegistryEngine]
    ELECTRICAL[ElectricalEngine]
    POWER[PowerEngine]
    PHYSICAL[PhysicalLayoutEngine]
    THERMAL[ThermalCoolingEngine]
    SIM[SimulationRuntimeEngine]
    DIAG[DiagnosticsEngine]
    PANEL[Problems Panel - UI]
    FILE[simulation/diagnostics.json]

    PROJECT   --> DIAG
    REGISTRY  --> DIAG
    ELECTRICAL --> DIAG
    POWER     --> DIAG
    PHYSICAL  --> DIAG
    THERMAL   --> DIAG
    SIM       --> DIAG
    DIAG      --> PANEL
    DIAG      --> FILE
```

## Internal Flow

```mermaid
flowchart LR
    IN[Diagnostic from any engine] --> NORM[normalize]
    NORM --> DEDUP{Content hash\nalready seen?}
    DEDUP -- yes --> DROP[Discard]
    DEDUP -- no  --> STORE[diagnostics_ vector]
    STORE --> SORT[listAll / summarize]
    SORT --> OUT[Problems Panel / CLI]
    STORE --> SAVE[simulation/diagnostics.json]
```

## File Layout

```
daemon/
  include/nexussim/diagnostics/
    Diagnostic.hpp              — types: DiagnosticSeverity, DiagnosticCategory,
                                  Diagnostic, DiagnosticSummary, result types
    DiagnosticsEngine.hpp       — public API
    DiagnosticConverters.hpp    — toCanonical() overloads for per-engine private types

  src/
    core/Diagnostic.cpp         — diagnosticSeverityToString / diagnosticCategoryToString
    diagnostics/DiagnosticsEngine.cpp

  tests/
    diagnostics_engine_tests.cpp    — 11 tests
    validate_all_tests.cpp          — 10 tests covering all converters + aggregation
```

## DiagnosticConverters

Each engine owns its own diagnostic struct and severity enum so it can evolve
independently. `DiagnosticConverters.hpp` is the aggregation boundary: it provides
`toSeverity()` and `toCanonical()` inline overloads that convert each engine's
private type to the canonical `Diagnostic` used by DiagnosticsEngine.

```cpp
// Usage at the aggregation boundary (cmdValidateAll in main.cpp):
for (const auto& d : electricalEngine.validate().diagnostics)
    diagsEngine.addDiagnostic(toCanonical(d));   // ElectricalDiagnostic → Diagnostic

for (const auto& d : physicalEngine.validate())
    diagsEngine.addDiagnostic(d);                 // already canonical — no converter
```

| Engine | Source type | `toCanonical()` category |
|---|---|---|
| ElectricalEngine | `ElectricalDiagnostic` | `DiagnosticCategory::Wiring` |
| PowerEngine | `PowerDiagnostic` | `DiagnosticCategory::Power` |
| NetworkEngine | `NetworkDiagnostic` | `DiagnosticCategory::Network` |
| FirmwareEngine | `FirmwareDiagnostic` | `DiagnosticCategory::FirmwareBinding` |
| PluginEngine | `PluginDiagnostic` | `DiagnosticCategory::ComponentRegistry` |
| PhysicalLayoutEngine | `Diagnostic` | `DiagnosticCategory::PhysicalLayout` (direct) |

## Public API

```cpp
class DiagnosticsEngine {
public:
    // Project persistence
    DiagnosticsLoadResult loadProject(const std::filesystem::path& projectRoot);
    DiagnosticSaveResult  save(const std::filesystem::path& projectRoot);

    // Normalized add with content dedup
    DiagnosticAddResult addDiagnostic(Diagnostic diagnostic);
    std::size_t         addDiagnostics(std::vector<Diagnostic> diagnostics);

    // Legacy mutators — backward compatible
    void add(Diagnostic diagnostic);
    void report(Diagnostic diagnostic);
    void clear() noexcept;
    void clearByRule(const std::string& ruleId) noexcept;

    // New mutators
    DiagnosticClearResult clearBySource(const std::string& sourceEngine) noexcept;

    // Sorted accessors
    std::vector<Diagnostic> listAll() const;
    std::vector<Diagnostic> listBySeverity(DiagnosticSeverity severity) const;
    DiagnosticSummary       summarize() const noexcept;

    bool hasErrors() const noexcept;  // true if Fatal or Error present
};
```

## Severity Levels

| Severity  | Priority | Description                                        |
| --------- | -------- | -------------------------------------------------- |
| `Fatal`   | 0        | System-level failure — simulation must be blocked  |
| `Error`   | 1        | Invalid configuration — must be fixed before use   |
| `Warning` | 2        | Risk detected — should be reviewed                 |
| `Info`    | 3        | Informational — no action required                 |
| `Hint`    | 4        | Suggestion — optional improvement                  |

`hasErrors()` returns `true` for both `Fatal` and `Error` severity.
`DiagnosticSummary.hasBlockers` is `true` if `fatal > 0 || errors > 0`.

## Normalization

`addDiagnostic()` runs every incoming diagnostic through a normalization step
before storing it:

| Field          | Missing value replaced with                               |
| -------------- | --------------------------------------------------------- |
| `ruleId`       | `"UNKNOWN_DIAGNOSTIC"`                                    |
| `sourceEngine` | `"UnknownEngine"`                                         |
| `id`           | Deterministic hash: `"diag-" + hex(hash(src:rule:msg))`  |
| `createdAt`    | Current UTC ISO-8601 timestamp                            |

## Content Deduplication

The deterministic ID encodes `sourceEngine + ":" + ruleId + ":" + message`.
Two diagnostics with identical values for those three fields produce the same
ID and are therefore deduplicated — only the first is kept. This ensures that
repeated validation passes from the same engine do not accumulate duplicate
entries.

`clearBySource(sourceEngine)` removes all diagnostics from one engine, allowing
it to re-emit fresh results on the next validation pass without accumulating stale
problems.

## Sorting

`listAll()` uses `std::stable_sort` with the severity priority table above.
Insertion order is preserved within the same severity level.

## JSON Persistence

`save()` writes to `{projectRoot}/simulation/diagnostics.json`.
`loadProject()` reads it back; missing file returns success with `loadedCount=0`.

```json
{
  "schemaVersion": "0.1.0",
  "diagnostics": [
    {
      "id": "diag-a1b2c3d4",
      "severity": "error",
      "category": "power",
      "code": "POWER_RAIL_OVERLOAD",
      "message": "5V rail peak draw exceeds maximum current",
      "reason": "Sum of peak consumer currents exceeds rail capacity",
      "hint": "Reduce load or add a higher-capacity regulator",
      "sourceEngine": "PowerEngine",
      "createdAt": "2026-05-18T14:32:00Z",
      "affectedNodes": ["motor_1", "motor_2"],
      "affectedConnections": [],
      "affectedFiles": []
    }
  ]
}
```

Field mapping between `Diagnostic` struct and JSON:

| Struct field   | JSON key              |
| -------------- | --------------------- |
| `ruleId`       | `"code"`              |
| `suggestedFix` | `"hint"`              |
| `sourceEngine` | `"sourceEngine"`      |
| `createdAt`    | `"createdAt"`         |

## CLI Commands

```bash
nexussim_daemon diagnostics         <project-path>
nexussim_daemon diagnostics-summary <project-path>
nexussim_daemon clear-diagnostics   <project-path>
```

`diagnostics` exits with code 1 if any Fatal or Error is present.

## Backward Compatibility

The existing `add()`, `report()`, `clear()`, `clearByRule()`, `bySeverity()`,
`byCategory()`, `findById()`, `hasErrors()`, `count()`, and `countBySeverity()`
methods are unchanged. All existing callers compile and pass without modification.
