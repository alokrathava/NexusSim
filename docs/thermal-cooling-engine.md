# Thermal / Cooling Engine

Thermal analysis and cooling validation.

## Status

TODO(nexussim-mvp) — Not yet implemented.

## Purpose

Validate thermal safety:

- Component temperature limits
- Regulator dissipation
- Cooling adequacy
- Thermal shutdown risk
- Battery thermal safety

## MVP Validation Rules

- [ ] Linear regulator dissipation within limits
- [ ] Motor driver temperature within limits
- [ ] MCU/SBC operating temperature safe
- [ ] Battery temperature safe
- [ ] Fan airflow not blocked
- [ ] Heatsink present for high-dissipation components
- [ ] Thermal clearance around hot components
- [ ] Enclosure has ventilation
- [ ] Fan power adequate
- [ ] Fan controlled properly (PWM if needed)

## Approximate Models

Simplified thermal calculations:

```text
P_dissipated = (V_in - V_out) × I_out  (linear regulator)
T_rise = P × R_thermal
T_component = T_ambient + T_rise
```

## Component Thermal Data

From component definitions:

```json
{
  "thermal": {
    "operatingTemperature": { "min": -40, "max": 85 },
    "thermalResistance": 50,
    "dissipation": 0.5
  }
}
```

- `operatingTemperature` — Min/max junction temperature
- `thermalResistance` — °C/W (component + mounting)
- `dissipation` — Typical power dissipation in watts

## Example Diagnostics

### Regulator Overheating

```
[warning] Linear regulator dissipating 1.5W at 10A load
Reason: Regulator operating near thermal limit (may throttle or shut down)
Suggested fix: Use higher-voltage battery or buck converter, add heatsink
Affected nodes: regulator_1
Rule ID: thermal.regulator_dissipation
```

### Missing Fan for SBC

```
[warning] Raspberry Pi without cooling fan at 1A load
Reason: Pi may thermal throttle under sustained load
Suggested fix: Add 5V or 12V cooling fan with intake/exhaust
Affected nodes: raspberrypi_1
Rule ID: thermal.sbc_cooling
```

## TODO

- [ ] Implement dissipation calculation
- [ ] Implement temperature estimation
- [ ] Implement thermal clearance checks
- [ ] Implement cooling requirement detection
- [ ] Component thermal database
