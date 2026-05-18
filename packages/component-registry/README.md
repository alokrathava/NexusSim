# @nexussim/component-registry

Hardware component definitions for NexusSim.

## Purpose

This package contains:

1. **Component JSON definitions** in `components/` — hardware specs
2. **Registry API** in `src/` — component loading and querying
3. **Validation scripts** in `scripts/` — definition validation

**Note:** These are hardware component definitions, not React UI components.

## Structure

```
components/
├── boards/              # Microcontroller boards
├── sensors/             # Sensor modules
├── actuators/           # Motors, servos, etc.
├── power/               # Batteries, converters, regulators
├── cooling/             # Fans, heatsinks
├── outputs/             # LEDs, displays
├── mechanical/          # Wheels, chassis
└── inputs/              # Buttons, switches (future)
```

## Component Definition Format

Each component is a JSON file following `component.schema.json`:

```json
{
  "id": "board.esp32.devkit",
  "name": "ESP32 DevKit",
  "category": "Boards/Microcontroller/ESP32",
  "simulationLevel": "functional",
  "pins": [
    {
      "id": "GPIO0",
      "name": "GPIO 0",
      "type": "gpio",
      "voltage": 3.3,
      "maxCurrent": 0.04,
      "tolerance": "3.3V tolerant"
    }
  ],
  "electrical": {
    "operatingVoltage": 3.3,
    "maxCurrent": 0.5,
    "powerConsumption": 0.08
  },
  "physical": {
    "dimensions": { "length": 49, "width": 26, "height": 13 },
    "mass": 9,
    "mounting": "modular"
  },
  "thermal": { "operatingTemperature": { "min": -40, "max": 85 } },
  "visual": { "icon": "esp32", "color": "#1a1a1a" },
  "validation": { "status": "official", "issues": [] }
}
```

## Validation

Validate all components:

```bash
npm run validate
npm run test
```

Validation checks:
- Required fields present
- Field types correct
- ID format valid (kebab-case)
- Name non-empty
- Category non-empty
- Validation status in allowed values

## Adding New Components

1. Create a JSON file in the appropriate `components/` subdirectory
2. Follow the `component.schema.json` structure
3. Run `npm run validate` to check
4. Commit to git

Example: Adding a new sensor

```json
// components/sensors/my-sensor.json
{
  "id": "sensor.mysensor.v1",
  "name": "My Sensor v1",
  "category": "Sensors/Temperature",
  "simulationLevel": "functional",
  "pins": [ ... ],
  "electrical": { ... },
  "physical": { ... },
  "thermal": { ... },
  "visual": { ... },
  "validation": { "status": "official", "issues": [] }
}
```

## Current Components (MVP)

- [x] ESP32 DevKit
- [x] HC-SR04 Ultrasonic Sensor
- [x] SG90 Servo
- [x] Generic LED
- [x] Generic Battery Pack
- [x] Generic Buck Converter
- [ ] TODO: More boards (Arduino, Raspberry Pi, STM32)
- [ ] TODO: More sensors (temperature, humidity, motion)
- [ ] TODO: More actuators (DC motor, motor driver)
- [ ] TODO: More power components (BMS, voltage regulators)
- [ ] TODO: Cooling fans
- [ ] TODO: Wheels, chassis, mechanical parts

## Future: Runtime Loading

In the future, components may be:

1. Loaded from JSON files at startup
2. Loaded from plugin packages
3. Dynamically registered from code
4. Published to a component marketplace

For now, components are static JSON files in this directory.

## API

```typescript
import { createRegistry, registerComponent } from '@nexussim/component-registry';

const registry = createRegistry();

// Register a component (future: loaded from JSON)
// registerComponent(registry, componentDef);

// Query components
const esp32 = registry.getComponent('board.esp32.devkit');
const sensors = registry.listByCategory('Sensors');
const allComponents = registry.listComponents();
```

## Status

- [x] Schema integration
- [x] MVP component definitions
- [x] Validation script
- [ ] TODO(nexussim-mvp): Runtime component loading from JSON
- [ ] TODO(nexussim-mvp): Plugin component discovery
- [ ] TODO(nexussim-mvp): Component marketplace API
