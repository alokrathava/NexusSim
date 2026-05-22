---
id: iot-sensor-network
title: IoT Sensor Network
sidebar_label: IoT Sensor Network
---

# IoT Sensor Network

A multi-node battery-powered environmental sensor network with a Raspberry Pi gateway.

---

## Goal

Design, validate, and simulate a distributed IoT sensor network with:
- Multiple battery-powered sensor nodes (ESP32-based)
- A Raspberry Pi gateway for data collection and forwarding
- Wi-Fi mesh connectivity
- Long battery runtime optimization

---

## Hardware

### Gateway Node

| Component | Role |
|---|---|
| Raspberry Pi 4B | Gateway, MQTT broker, cloud bridge |
| Wi-Fi router (USB) | Local AP for sensor node connections |
| 5V wall adapter | Mains-powered gateway |

### Sensor Nodes (×4)

| Component | Role |
|---|---|
| ESP32 DevKit | Node MCU, Wi-Fi, sensor processing |
| DHT22 | Temperature + humidity sensor |
| Generic LED | Status indicator |
| LiPo Battery 1S (3.7V, 2000mAh) | Node power source |
| Buck converter / LDO | 3.3V regulation from battery |

---

## Opening in NexusSim

1. Open NexusSim.
2. Click **Open Project**.
3. Navigate to `examples/iot-sensor-network/`.
4. Open the project.

---

## Network Topology

The NexusSim Network Topology view shows:

```
Wi-Fi Network (192.168.1.0/24)
├── Gateway: Raspberry Pi 4B (192.168.1.1)
│   └── Wi-Fi Router
├── Node 1: ESP32 (192.168.1.101)
│   └── DHT22 sensor
├── Node 2: ESP32 (192.168.1.102)
│   └── DHT22 sensor
├── Node 3: ESP32 (192.168.1.103)
│   └── DHT22 sensor
└── Node 4: ESP32 (192.168.1.104)
    └── DHT22 sensor
```

All sensor nodes connect to the gateway over Wi-Fi. Path resolver shows all nodes reachable from gateway.

---

## Battery and Runtime Planning

This is the primary engineering concern for the sensor network — battery life at each node.

### Node Power Budget

| Consumer | Current Draw | Mode |
|---|---|---|
| ESP32 (active Wi-Fi) | 240mA | During transmission |
| ESP32 (deep sleep) | 10µA | Between measurements |
| DHT22 | 1.5mA | During measurement |
| LED (status) | 10mA | Brief pulses |

Expected runtime analysis from Power Engine:
- With 2000mAh 1S LiPo:
  - At 5-minute measurement interval: **~4–6 months battery life** (mostly deep sleep)
  - At 1-minute measurement interval: **~3–4 weeks battery life**

Expected power validation:
```
Info: ESP32 sleep current with DHT22 interval is within battery capacity.
Warning: LED on continuously — reduce to brief pulses to extend battery life.
```

---

## Validation Workflow

### Step 1: Check Physical Layout

Each sensor node should have:
- Battery in base position
- ESP32 in control position
- DHT22 in peripherals (any side/zone — depends on placement)
- Antenna zone clear of metallic obstructions

Expected warnings if antenna is blocked:
```
Warning: ESP32 Wi-Fi antenna zone adjacent to battery (metal). Signal degradation risk.
```

### Step 2: Check Electrical Problems

Common issues in sensor networks:
- DHT22 data line requires 10kΩ pull-up resistor to VCC
- ESP32 3.3V GPIO should not directly drive LEDs without a current-limiting resistor

Expected electrical warnings:
```
Warning: DHT22 DATA pin has no pull-up detected.
Warning: LED directly connected to ESP32 GPIO — missing current-limiting resistor.
```

### Step 3: Check Network Topology

Verify all 4 nodes appear in the network view. Verify each node is reachable from the gateway.

### Step 4: Check Runtime Simulation

The Runtime Simulation view shows per-node simulated state:
- DHT22 temperature reading (default 22.0°C)
- DHT22 humidity reading (default 55.0%)
- LED state (off)
- Battery charge level (100%)

Use the sensor injection panel to simulate temperature or humidity spikes on individual nodes.

---

## Expected Problems Panel Results

| Severity | Category | Message |
|---|---|---|
| Warning | electrical | DHT22 DATA pin missing pull-up resistor on Node 1–4. |
| Warning | electrical | LED current-limiting resistor missing on Node 1–4. |
| Warning | power | LED on continuously increases average current draw significantly. |
| Info | network | All 4 sensor nodes reachable from gateway. |
| Info | physical_layout | ESP32 antenna zone is clear on all nodes. |

---

## Documentation and Export Flow

After validation:

1. Export diagnostics to capture all findings:
   ```bash
   nexussim_daemon export-diagnostics --project . --output diagnostics.json
   ```

2. Use the diagnostics JSON in your hardware review documentation.

3. Export the project archive:
   ```bash
   nexussim_daemon export-project --project . --output iot-sensor-network.nxs
   ```

UI export is **pending implementation**.

---

## Current Availability Status

| Feature | Status |
|---|---|
| Project files in examples/ | ✅ Available |
| Hardware Topology (multi-node) | ✅ Reads project file |
| Physical Layout per node | ✅ Reads project file |
| Network Topology (multi-node mesh) | ✅ Live daemon data |
| Power/battery runtime estimation | ✅ Live daemon data |
| Problems Panel | ✅ Live daemon validation |
| Runtime Simulation per node | ✅ Live daemon data |
| Node-to-node latency simulation | ❌ Pending |
| Deep sleep power modeling | ❌ Pending (approximation only) |
| Schematic export | ❌ Pending |

---

## Key Learning Points

- **Sleep current matters:** At 5-minute intervals, ESP32 spends >99% of time in deep sleep. Total power is dominated by sleep current, not active transmission.
- **Pull-up resistors:** DHT22 and I2C peripherals require pull-up resistors — NexusSim detects missing pull-ups as electrical warnings.
- **Antenna clearance:** ESP32 on-chip Wi-Fi antenna is weak — metallic objects within 1cm cause significant attenuation. Keep battery below or behind the ESP32 board.
- **LED current:** Status LEDs should be brief pulses, not continuously on, to preserve battery in sensor node designs.
