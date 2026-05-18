# ComponentRegistryEngine Architecture

## Overview

`ComponentRegistryEngine` is the authoritative hardware component definition store in the NexusSim daemon. It loads, validates, indexes, and exposes component metadata to all downstream engines — Electrical, Power, Physical, Simulation, and Diagnostics.

No component metadata is hardcoded in downstream engines. Every engine resolves components through `getComponentById()`.

---

## Responsibilities

| Responsibility | Owned by |
|---|---|
| Load built-in component definitions | `ComponentRegistryEngine` |
| Load project-local component overrides | `ComponentRegistryEngine` |
| Validate component JSON against schema | `ComponentRegistryEngine` |
| Resolve component by ID | `ComponentRegistryEngine` |
| Search/filter components by category, tag, pin type, name | `ComponentRegistryEngine` |
| Produce diagnostics for invalid or duplicate components | `ComponentRegistryEngine` |
| Electrical pin/interface metadata | `ElectricalPowerEngine` (reads from registry) |
| Physical placement rules | `PhysicalLayoutEngine` (reads from registry) |
| Simulation behavior | `SimulationRuntimeEngine` (reads from registry) |

---

## Component Definition Schema

```json
{
  "id": "board.esp32.devkit",
  "name": "ESP32 DevKit",
  "category": "Boards/Microcontroller/ESP32",
  "description": "...",
  "simulationLevel": "functional",
  "tags": ["microcontroller", "wifi", "esp32"],
  "pins": [
    {
      "id": "GPIO18",
      "name": "GPIO 18 (PWM)",
      "type": "pwm",
      "voltage": 3.3,
      "maxCurrent": 0.04,
      "tolerance": "3.3V tolerant"
    }
  ],
  "electrical": {
    "operatingVoltage": 3.3,
    "maxCurrent": 0.5,
    "quiescentCurrent": 0.05,
    "peakCurrent": 1.2,
    "powerConsumption": 0.08
  },
  "physical": {
    "dimensions": { "length": 49, "width": 26, "height": 13 },
    "mass": 9,
    "mounting": "modular"
  },
  "thermal": {
    "operatingTemperature": { "min": -40, "max": 85 },
    "thermalResistance": 50,
    "dissipation": 0.5
  },
  "validation": {
    "status": "official",
    "issues": []
  }
}
```

### Field rules

| Field | Rule |
|---|---|
| `id` | Required, non-empty string. Must be unique across the registry. |
| `name` | Required, non-empty string. |
| `category` | Required, non-empty string. Hierarchical segments separated by `/`. |
| `simulationLevel` | One of `functional`, `behavioral`, `stub`. |
| `electrical.operatingVoltage` | Must be >= 0. |
| `electrical.maxCurrent` | Must be >= 0. |
| `electrical.peakCurrent` | Must be >= 0. |
| `physical.dimensions.*` | All values must be >= 0. |
| `physical.mass` | Must be >= 0. |
| `pins[].id` | Required, non-empty. |
| `pins[].voltage` | Must be >= 0. |
| `pins[].maxCurrent` | Must be >= 0. |

---

## Registry Loading

The engine supports three loading paths:

1. **`loadFromFile(path)`** — Loads a JSON array of component definitions from a single file. Used for `builtin-components.json`.

2. **`loadFromDirectory(dirPath)`** — Loads each `.json` file in the directory as a single component object. Compatible with the `packages/component-registry` format.

3. **`loadProjectComponents(projectRoot)`** — Loads `<projectRoot>/components/local-components.json`. Format: `{"schemaVersion":"...","components":[...]}`. Project-local IDs must not conflict with built-in IDs.

Loading order is: built-ins first, then project-local. Duplicate IDs are skipped and reported as warnings. Invalid definitions are skipped and reported as errors.

---

## C++ API

```cpp
namespace nexussim::registry {

class ComponentRegistryEngine {
public:
  // Load from a JSON array file (built-in registry format).
  ComponentRegistryResult loadFromFile(const fs::path& filePath);

  // Load from a directory of per-component JSON files.
  ComponentRegistryResult loadFromDirectory(const fs::path& dirPath);

  // Load project-local overrides from <projectRoot>/components/local-components.json.
  ComponentRegistryResult loadProjectComponents(const fs::path& projectRoot);

  // Remove all loaded components.
  void clear() noexcept;

  // Lookup a component by id (case-sensitive).
  ComponentLookupResult getComponentById(const std::string& componentId) const;

  // Filter components. Empty query fields are ignored (match all).
  ComponentSearchResult searchComponents(const ComponentSearchQuery& query) const;

  // Validate a raw JSON string against the schema. Does not add to the store.
  ComponentValidationResult validateComponentJson(const std::string& json) const;

  // Return all components in insertion order.
  std::vector<ComponentDefinition> listAllComponents() const;

  std::size_t componentCount() const noexcept;
};

} // namespace nexussim::registry
```

### Result types

| Type | Fields |
|---|---|
| `ComponentRegistryResult` | `success`, `loadedCount`, `skippedCount`, `diagnostics`, `errorCode`, `errorMessage` |
| `ComponentLookupResult` | `found`, `component` (optional), `errorMessage` |
| `ComponentSearchResult` | `components`, `totalCount` |
| `ComponentValidationResult` | `valid`, `errors`, `warnings` |

---

## CLI Commands

```bash
# List all components loaded from the built-in registry
nexussim_daemon list-components

# List components from an explicit registry file
nexussim_daemon list-components --registry path/to/builtin-components.json

# Search by category prefix (case-insensitive)
nexussim_daemon search-components --category Boards

# Search by tag
nexussim_daemon search-components --tag wifi

# Search by pin type
nexussim_daemon search-components --pin-type i2c

# Search by name substring
nexussim_daemon search-components --name ultrasonic

# Show a specific component
nexussim_daemon show-component board.esp32.devkit

# Validate a project's local component overrides
nexussim_daemon validate-components D:/Projects/MyRobot
```

If `--registry` is omitted, the daemon searches for `registry/components/builtin-components.json` relative to the working directory.

---

## Architecture Diagram

```mermaid
flowchart TD
    PROJECT[ProjectEngine]
    REGISTRY[ComponentRegistryEngine]
    ELECTRICAL[ElectricalPowerEngine]
    POWER[PowerEngine]
    PHYSICAL[PhysicalLayoutEngine]
    RUNTIME[SimulationRuntimeEngine]
    DIAGNOSTICS[DiagnosticsEngine]

    BUILTIN[Built-in Component Registry\nregistry/components/builtin-components.json]
    LOCAL[Project Local Components\ncomponents/local-components.json]

    PROJECT --> REGISTRY
    BUILTIN --> REGISTRY
    LOCAL --> REGISTRY
    REGISTRY --> ELECTRICAL
    REGISTRY --> POWER
    REGISTRY --> PHYSICAL
    REGISTRY --> RUNTIME
    REGISTRY --> DIAGNOSTICS
```

---

## Built-In Component Registry

The built-in registry is at `daemon/registry/components/builtin-components.json`.

MVP components:

| ID | Name | Category |
|---|---|---|
| `board.esp32.devkit` | ESP32 DevKit | Boards/Microcontroller/ESP32 |
| `board.arduino.uno` | Arduino Uno (Compatible) | Boards/Microcontroller/AVR |
| `output.led.generic` | Generic LED | Outputs/LED |
| `input.button.generic` | Generic Push Button | Inputs/Button |
| `actuator.servo.sg90` | SG90 Micro Servo | Actuators/Servo |
| `actuator.motor.dc.generic` | Generic DC Motor | Actuators/Motor/DC |
| `sensor.hcsr04.generic` | HC-SR04 Ultrasonic Distance Sensor | Sensors/Distance/Ultrasonic |
| `power.battery.generic` | Generic Battery Pack | Power/Battery |
| `power.buckconverter.generic` | Generic Buck Converter | Power/Converter |
| `driver.motor.l298n` | L298N Dual H-Bridge Motor Driver | Drivers/Motor |
| `board.sbc.generic` | Generic SBC | Boards/SBC |
| `sensor.camera.generic` | Generic Camera Module | Sensors/Vision/Camera |
| `sensor.lidar.generic` | Generic LiDAR Module | Sensors/Distance/LiDAR |
| `network.wifi.generic` | Generic Wi-Fi Module | Network/WiFi |

---

## Validation Rules

| Rule | Severity | Diagnostic ID |
|---|---|---|
| JSON parse error | Error | `registry.parse_error` |
| Non-object component definition | Error | `registry.invalid_type` |
| Missing required field (`id`, `name`, `category`) | Error | `registry.schema_error` |
| Negative electrical or physical values | Error | `registry.schema_error` |
| Duplicate component ID | Warning | `registry.duplicate_id` |
| Unknown `simulationLevel` value | Warning | `registry.schema_warning` |
| File read failure | Warning | `registry.file_read_failed` |

Invalid components are skipped and added to the `diagnostics` list on the result. The engine never crashes on bad input.

---

## Extension Points

The engine is designed for future extension:

- **Plugin-provided components**: Call `loadFromFile()` or `loadFromDirectory()` with a plugin-owned path after the built-in load.
- **Versioned components**: The `ComponentDefinition` struct can be extended with a `version` field; the store key can become `id@version`.
- **Hot-reload**: Call `clear()` and re-load to refresh at runtime.
