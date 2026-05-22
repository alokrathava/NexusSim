---
id: raspberry-pi-camera-robot
title: Raspberry Pi Camera Robot
sidebar_label: RPi Camera Robot
---

# Raspberry Pi Camera Robot

A wheeled mobile robot with camera vision, motor control, and wireless connectivity.

---

## Goal

Design, validate, and simulate a Raspberry Pi-based mobile robot with:
- Camera-based navigation
- Two-motor differential drive
- Battery-powered operation with thermal management
- Wi-Fi connectivity

---

## Hardware

| Component | Role | Simulation Level |
|---|---|---|
| Raspberry Pi 5 | Main compute board (SBC) | Placeholder — display only |
| Raspberry Pi Camera Module 3 | Vision input | Placeholder — display only |
| L298N Motor Driver | Dual motor control | Functional |
| 2× DC Motor (6V) | Drive wheels | Functional |
| LiPo Battery 4S (14.8V) | Power source | Functional |
| Buck Converter (12V → 5V) | Raspberry Pi power | Placeholder |
| Buck Converter (12V → 6V) | Motor driver power | Placeholder |
| Cooling Fan (5V) | Raspberry Pi thermal management | Functional |
| Wi-Fi Module (USB or onboard) | Wireless communication | Placeholder |

---

## Opening in NexusSim

1. Open NexusSim.
2. Click **Open Project**.
3. Navigate to `examples/raspberry-pi-camera-robot/`.
4. Open the project.

---

## Project Screens to Review

### Hardware Topology View

Shows the system graph:
- Raspberry Pi 5 (SBC, Upper layer)
- L298N motor driver connected to RPi GPIO
- 2 DC motors connected to L298N outputs
- Battery → 5V buck → RPi power rail
- Battery → 6V buck → motor rail
- Cooling fan on RPi GPIO PWM pin

### Physical Layout View

Layers:
- **Base:** Wheels, DC motors
- **Power:** Battery, BMS, 2× Buck converters
- **Control:** L298N motor driver, wiring hub
- **Compute:** Raspberry Pi 5
- **Peripherals:** Camera (front zone), cooling fan (top zone)

**What to look for:**
- Camera placed in **front** zone — should pass FOV check
- Fan placed in **top** zone pointing upward — should pass airflow check
- Battery in **base** layer, centered — should pass CoG check
- Raspberry Pi in **compute** layer with fan clearance

### Network Topology View

Shows:
- Raspberry Pi on Wi-Fi network (192.168.1.100)
- Gateway (192.168.1.1)
- No other nodes (single-board system)

### Power Analysis

- Battery: 4S LiPo 14.8V
- 5V rail: RPi 5 (5A peak), cooling fan (0.5A)
- 6V rail: L298N (2A), 2× motors (1.5A each at stall)
- Buck converter load check

### Runtime Simulation View

Simulated state:
- L298N motor speed: 0 RPM (stopped)
- Fan: off (idle state)
- GPIO states: motor direction pins LOW

---

## Expected Problems Panel Results

| Severity | Category | Message |
|---|---|---|
| Warning | thermal | Raspberry Pi 5 detected without thermal clearance for cooling fan. |
| Warning | power | Motor stall current (3A total) may exceed buck converter peak rating. |
| Info | physical_layout | Camera is in correct forward-facing zone. |
| Info | physical_layout | Battery is centered at base layer — CoG check passed. |

---

## Validation Workflow

1. Open **Problems Panel**.
2. Review thermal and power warnings.
3. Check that camera FOV and battery placement pass.
4. Fix any errors before considering the design ready for hardware.

---

## Current Availability Status

| Feature | Status |
|---|---|
| Project files in examples/ | ✅ Available |
| Hardware Topology view | ✅ Reads project file |
| Physical Layout view | ✅ Reads project file |
| Problems Panel | ✅ Live daemon validation |
| Network Topology view | ✅ Live daemon data |
| Runtime Simulation view | ✅ Live daemon data |
| Canvas editing (add/move components) | ❌ Pending |
| Schematic export | ❌ Pending |

---

## Key Learning Points

- **Thermal placement:** Raspberry Pi 5 requires a cooling fan with clear airflow above it.
- **Power rail separation:** Keep motor power (6V) and compute power (5V) on separate rails from the same battery via separate buck converters.
- **Camera placement:** Camera must be in the front zone to avoid FOV obstruction warnings.
- **Weight distribution:** Battery at base layer keeps center of gravity low — important for stability at speed.
