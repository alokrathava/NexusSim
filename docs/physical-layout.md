# Physical Layout Engine

Component arrangement and mechanical validation.

## Status

TODO(nexussim-mvp) — Not yet implemented.

## Purpose

Validate physical arrangement of components in the device:

- Robot/robot base
- IoT enclosure
- Embedded system
- Vehicle

## Zones

Physical layout is organized in zones (layers):

- **Bottom** — Base, wheels, motors, battery, motor drivers
- **Middle** — MCU, power regulators, wiring hubs
- **Top** — Expansion boards, cooling, Wi-Fi module
- **Front** — Sensors (ultrasonic, LiDAR, camera)
- **Side** — Side sensors, encoders, ventilation
- **Rear** — Service zone (charging, debug port)

## MVP Validations

Check:

- [ ] Battery mounted low and centered
- [ ] Wheels properly aligned with motors
- [ ] Sensor field of view not blocked
- [ ] LiDAR/camera mounted correctly
- [ ] Fan intake/exhaust not blocked
- [ ] Thermal clearance around hot components
- [ ] Cable routing avoids moving parts
- [ ] Debug/charging ports accessible
- [ ] Antenna not blocked by metal/battery
- [ ] Center of gravity reasonable
- [ ] Weight well distributed
- [ ] Moving parts clear of fixed parts
- [ ] Heat sources away from battery

## View Type

MVP: **2D Layered Top/Side View**

Not 3D. Not CAD. Simple 2D layout with layers.

## Data Model

See `packages/schema/schemas/physical-layout.schema.json`

## Rules

Physical layout rules should:

1. Validate placements against zone constraints
2. Check sensor FOV against obstacles
3. Check center of gravity
4. Warn on thermal issues
5. Produce actionable diagnostics

Example:

```text
[warning] Battery height too high
Reason: Center of gravity will be unstable
Suggested fix: Move battery to bottom layer
Affected component: battery_1 (zone_middle)
```

## TODO

- [ ] 2D view implementation
- [ ] Placement validation rules
- [ ] FOV calculation
- [ ] COG calculation
- [ ] Thermal proximity checks
