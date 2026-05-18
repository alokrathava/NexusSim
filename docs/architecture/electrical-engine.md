# ElectricalEngine Architecture

## Overview

The `ElectricalEngine` owns the schematic data model for a NexusSim project.
It manages component instances, nets, pin connections, and runs structural +
electrical validation rules. Diagnostics feed the Problems Panel.

This engine is distinct from `ElectricalPowerEngine`, which runs MVP power
rules (voltage mismatch, common ground) against the `HardwareGraphEngine`
runtime graph. `ElectricalEngine` owns the persisted JSON files and the full
validation pipeline.

---

## Component Diagram

```mermaid
flowchart TD
    PROJECT[ProjectEngine]
    REGISTRY[ComponentRegistryEngine]
    ELECTRICAL[ElectricalEngine]
    POWER[ElectricalPowerEngine]
    DIAGNOSTICS[DiagnosticsEngine]
    SCHEMATIC[hardware/schematic.json]
    TOPOLOGY[hardware/topology.json]
    POWER_ENG[PowerEngine - Future]

    PROJECT --> ELECTRICAL
    REGISTRY --> ELECTRICAL
    ELECTRICAL --> SCHEMATIC
    ELECTRICAL --> TOPOLOGY
    ELECTRICAL --> POWER
    ELECTRICAL --> DIAGNOSTICS
    ELECTRICAL --> POWER_ENG
```

---

## File Layout

```
daemon/
├── include/nexussim/electrical/
│   ├── ElectricalTypes.hpp       — Data structures and result types
│   ├── SchematicStore.hpp        — Schematic JSON I/O and in-memory store
│   ├── ElectricalGraph.hpp       — Topology JSON I/O and graph model
│   ├── ElectricalValidator.hpp   — Pure validation rules (no mutation)
│   └── ElectricalEngine.hpp      — Public engine API
└── src/electrical/
    ├── SchematicStore.cpp
    ├── ElectricalGraph.cpp
    ├── ElectricalValidator.cpp
    └── ElectricalEngine.cpp

daemon/tests/
└── electrical_engine_tests.cpp   — 13 tests covering all MVP rules
```

---

## Data Model

### schematic.json

Stores component instances and nets.

```json
{
  "schemaVersion": "1.0.0",
  "components": [
    {
      "instanceId": "esp32-1",
      "componentId": "board.esp32.devkit",
      "displayName": "Main ESP32"
    }
  ],
  "nets": [
    {
      "netId": "net-gpio-led",
      "name": "GPIO LED Signal",
      "type": "signal",
      "connections": [
        { "instanceId": "esp32-1", "pin": "GPIO18" },
        { "instanceId": "led-1",   "pin": "ANODE"  }
      ]
    }
  ]
}
```

Net types: `signal` | `power` | `ground`

### topology.json

Stores the high-level graph of nodes and connections (component-level, not
pin-level). Used by downstream engines (Physical, Simulation) that need
topology without the full schematic detail.

```json
{
  "schemaVersion": "1.0.0",
  "nodes": [
    { "nodeId": "esp32-1", "componentId": "board.esp32.devkit" },
    { "nodeId": "led-1",   "componentId": "actuator.led.generic" }
  ],
  "connections": [
    { "from": "esp32-1", "to": "led-1", "kind": "signal" }
  ]
}
```

---

## Public API

```cpp
class ElectricalEngine {
public:
  // Attach registry for validation (non-owning pointer).
  void setRegistry(const ComponentRegistryEngine* registry);

  // Load hardware/schematic.json and hardware/topology.json.
  // Missing files → empty state (fresh project), not an error.
  ElectricalLoadResult loadProject(const std::filesystem::path& projectRoot);

  // Component instance management.
  ElectricalMutationResult addComponent(const AddElectricalComponentRequest&);
  ElectricalMutationResult removeComponent(const std::string& instanceId);

  // Net / pin-connection management.
  ElectricalMutationResult connectPins(const ConnectPinsRequest&);
  ElectricalMutationResult disconnectPins(const DisconnectPinsRequest&);

  // Run all validation rules; returns diagnostics.
  ElectricalValidationResult validate() const;

  // Persist both JSON files to disk.
  ElectricalSaveResult save();

  // Read-only accessors.
  std::vector<ElectricalNet>                listNets()       const;
  std::vector<ElectricalComponentInstance>  listComponents() const;
};
```

---

## Validation Rules

| Rule code                  | Severity | Condition                                                             |
| -------------------------- | -------- | --------------------------------------------------------------------- |
| `ELEC_DUPLICATE_INSTANCE`  | Error    | Two component instances share the same `instanceId`                   |
| `ELEC_MISSING_COMPONENT`   | Error    | A component or net reference uses an `instanceId` not in the registry |
| `ELEC_PIN_NOT_FOUND`       | Error    | A net connection references a pin that does not exist on the component|
| `ELEC_VOLTAGE_MISMATCH`    | Warning  | Two pins on the same signal net have different voltage levels         |
| `ELEC_MISSING_GROUND`      | Error    | Signal/power nets exist but no ground-type net is present             |
| `ELEC_MISSING_POWER`       | Warning  | Components are present but no power-type net is defined               |
| `ELEC_DANGLING_COMPONENT`  | Warning  | A component instance has no connections in any net                    |
| `ELEC_DUPLICATE_CONNECTION`| Warning  | The same pin appears in more than one net                             |
| `ELEC_PROTOCOL_MISMATCH`   | Error    | UART TX→TX, or I2C SDA+SCL on same net, or SPI MOSI+MISO on same net |

Registry-dependent rules (skipped if no registry is attached):
`ELEC_MISSING_COMPONENT`, `ELEC_PIN_NOT_FOUND`, `ELEC_VOLTAGE_MISMATCH`,
`ELEC_PROTOCOL_MISMATCH` (all protocol checks).

---

## CLI Commands

```bash
# Run electrical validation on a project.
nexussim_daemon validate-electrical <project-path> [--registry <path>]

# List component instances in the schematic.
nexussim_daemon list-electrical-components <project-path>

# List nets and their pin connections.
nexussim_daemon list-nets <project-path>
```

---

## Known Limitations (MVP)

- **Output-to-output conflict detection** is not implemented. The component
  schema does not include pin direction (`input`/`output`), so this rule cannot
  be derived from registry data alone. It will be added when pin direction is
  added to the component schema.
- Voltage mismatch is detected at the net level (max vs min voltage across all
  pins in a net). It does not model current flow or signal direction.
- ADC high-voltage input validation is deferred to the PowerEngine.
- PWM-capability pin requirements are deferred to the SimulationRuntimeEngine.

---

## Integration with PowerEngine (Future)

`ElectricalEngine` prepares power-related data for a future `PowerEngine`:
- Net type (`power` / `ground`) is captured in `ElectricalNet.type`.
- The topology graph (`topology.json`) exposes component-level connectivity.
- The validator's `checkPowerNetExists` / `checkGroundNetExists` rules set
  baseline expectations that PowerEngine extends with current and thermal checks.
