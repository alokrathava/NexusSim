# Electrical / Power Engine

Electrical validation and power estimation.

## Status

TODO(nexussim-mvp) — Not yet implemented.

## Purpose

Validate electrical safety and power budget:

- Voltage compatibility
- Current limits
- Power distribution
- Fault detection
- Battery/regulator adequacy

## MVP Validation Rules

### Voltage Checks

- [ ] Missing ground connections
- [ ] Voltage mismatch (5V → 3.3V GPIO)
- [ ] GPIO voltage tolerance exceeded
- [ ] Power supply voltage adequate
- [ ] Regulator output voltage correct

### Current Checks

- [ ] GPIO source current exceeded (typical 40mA limit)
- [ ] Motor current routed directly to GPIO (not allowed)
- [ ] Servo current routed directly to GPIO (not allowed)
- [ ] Regulator current limit exceeded
- [ ] Battery peak current exceeded
- [ ] Wire gauge adequate for current

### Power Checks

- [ ] Battery peak power adequate
- [ ] Regulator power dissipation acceptable
- [ ] Brownout risk (voltage drop under load)
- [ ] Sleep current acceptable

### Other Checks

- [ ] Common ground between all components
- [ ] Missing current-limiting resistor on LED
- [ ] Missing pull-up/pull-down resistor
- [ ] Backfeeding risk (motor driving GPIO)

## Approximate Models

Use approximations, not full SPICE:

```text
Power = Voltage × Current
RegulatorLoss = (V_in - V_out) × I_out
CurrentDrop = I × R
VoltageAtLoad = V_source - (I × R_wire)
```

## Example Diagnostics

### 5V Sensor on 3.3V GPIO

```
[error] HC-SR04 ECHO outputs 5V but ESP32 GPIO 18 is 3.3V tolerant
Reason: Direct connection may damage the GPIO input
Suggested fix: Add a voltage divider (10k + 20k resistors) or logic level shifter
Affected nodes: hcsr04_1, esp32_1
Affected pins: hcsr04_1:ECHO, esp32_1:GPIO18
Rule ID: electrical.logic_voltage_mismatch
```

### Motor Connected to GPIO

```
[error] DC Motor connected directly to GPIO
Reason: GPIO cannot supply motor current (typically 50mA+ stall current)
Suggested fix: Use a motor driver (L298, DRV8833, etc.)
Affected nodes: motor_1, esp32_1
Rule ID: electrical.motor_gpio_current
```

## TODO

- [ ] Implement voltage validation rules
- [ ] Implement current validation rules
- [ ] Implement power estimation
- [ ] Battery discharge curve lookup
- [ ] Regulator thermal calculation
- [ ] Wire gauge validation
