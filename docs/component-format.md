# Component Definition Format

All hardware components are defined in JSON following `component.schema.json`.

## File Location

Components are stored in `packages/component-registry/components/` organized by category:

```
components/
├── boards/                # Microcontrollers, SBCs
├── sensors/               # Distance, temperature, humidity, motion
├── actuators/             # Servos, DC motors, solenoids
├── power/                 # Batteries, converters, regulators
├── cooling/               # Fans, heatsinks
├── outputs/               # LEDs, displays
├── mechanical/            # Wheels, chassis, brackets
└── inputs/                # Buttons, switches, encoders
```

## Structure

```json
{
  "id": "category.type.variant",
  "name": "Human Readable Name",
  "category": "Category/Subcategory/Type",
  "description": "Detailed description",
  "simulationLevel": "functional|behavioral|register-accurate|none",
  "pins": [ { "id": "PIN_NAME", "name": "Display Name", "type": "gpio|pwm|uart|i2c|spi|can|analog|power|ground", "voltage": 3.3, "maxCurrent": 0.04 } ],
  "electrical": { "operatingVoltage": 3.3, "maxCurrent": 0.5, "powerConsumption": 0.08 },
  "physical": { "dimensions": { "length": 49, "width": 26, "height": 13 }, "mass": 9, "mounting": "modular|through-hole" },
  "thermal": { "operatingTemperature": { "min": -40, "max": 85 }, "thermalResistance": 50 },
  "visual": { "icon": "esp32", "color": "#1a1a1a" },
  "validation": { "status": "official|community|experimental", "issues": [] }
}
```

## Field Details

### id

Unique identifier (kebab-case):

```text
board.esp32.devkit
sensor.hcsr04.generic
actuator.servo.sg90
```

Format: `category.type.variant`

### name

Human-readable name (30-100 chars).

### category

Hierarchical category path:

```text
Boards/Microcontroller/ESP32
Sensors/Distance/Ultrasonic
Actuators/Servo
Power/Battery
```

### simulationLevel

How accurately the component is simulated:

- `functional` — Simulates behavior (e.g., GPIO state)
- `behavioral` — Simulates beyond simple behavior (e.g., servo angle over time)
- `register-accurate` — Simulates registers/timing (future)
- `none` — Not simulated

### pins

Array of pin definitions:

```json
{
  "id": "GPIO0",
  "name": "GPIO 0",
  "type": "gpio|pwm|uart|i2c|spi|can|analog|power|ground",
  "voltage": 3.3,
  "maxCurrent": 0.04,
  "tolerance": "3.3V tolerant|5V tolerant"
}
```

### electrical

Electrical properties:

```json
{
  "operatingVoltage": 3.3,
  "maxCurrent": 0.5,
  "quiescentCurrent": 0.05,
  "peakCurrent": 1.2,
  "powerConsumption": 0.08
}
```

All values in SI units (V, A, W).

### physical

Physical properties:

```json
{
  "dimensions": { "length": 49, "width": 26, "height": 13 },
  "mass": 9,
  "mounting": "modular|through-hole|surface-mount"
}
```

Dimensions in mm, mass in grams.

### thermal

Thermal properties (optional):

```json
{
  "operatingTemperature": { "min": -40, "max": 85 },
  "thermalResistance": 50,
  "dissipation": 0.5
}
```

Temperature in °C, resistance in °C/W, dissipation in W.

### visual

Visual representation hints:

```json
{
  "icon": "esp32",
  "color": "#1a1a1a"
}
```

### validation

Approval status and known issues:

```json
{
  "status": "official|community|experimental",
  "issues": [
    "5V output requires voltage divider for 3.3V input"
  ]
}
```

## Validation Rules

- All required fields must be present
- ID must be non-empty lowercase with dots/hyphens
- Name must be 1-200 chars
- Category must be non-empty
- Pins must be array
- Electrical must be object
- Physical must be object
- Validation status must be one of: official, community, experimental

Run validation:

```bash
npm run validate -w packages/component-registry
```

## Examples

See `packages/component-registry/components/` for examples:

- `boards/esp32-devkit.json` — Microcontroller board
- `sensors/hcsr04.json` — Sensor with 5V output
- `actuators/sg90-servo.json` — Servo motor
- `power/battery-generic.json` — Battery pack
- `outputs/led-generic.json` — Simple output device

## Adding New Components

1. Create JSON file in appropriate `components/*/` directory
2. Follow schema structure
3. Run `npm run validate` to check
4. Commit to git

## Future Enhancements

- [ ] Component variants (e.g., 3.3V vs 5V LED)
- [ ] Footprint library integration
- [ ] 3D model URLs
- [ ] Simulation script references
- [ ] Cost/sourcing metadata
- [ ] Certifications (CE, FCC, etc.)
