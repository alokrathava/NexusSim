---
id: jetson-orin-rover
title: NVIDIA Jetson Orin Rover
sidebar_label: Jetson Orin Rover
---

# NVIDIA Jetson Orin Rover

An autonomous AI-capable rover with depth sensing, LiDAR, IMU, and multi-channel wireless communication.

---

## Goal

Design, validate, and simulate a high-compute autonomous rover using NVIDIA Jetson Orin with:
- LiDAR-based mapping
- Depth camera for obstacle detection
- IMU for orientation and balance
- 4-wheel differential drive
- Multi-hop wireless network (Wi-Fi + cellular)
- High-capacity battery system with BMS and thermal management

---

## Hardware

| Component | Role | Notes |
|---|---|---|
| NVIDIA Jetson Orin NX (16GB) | AI compute board | High TDP — requires active cooling |
| Intel RealSense D435 Depth Camera | 3D obstacle detection | USB 3.0, forward zone |
| RPLiDAR A3 | 360° mapping | Requires unobstructed top mount |
| MPU-6050 IMU | Orientation, acceleration | I2C, control layer |
| 2× TB6612FNG Motor Controller | Motor control | Dual-channel |
| 4× DC Motor (12V) | Drive wheels | 2A per motor continuous |
| Lithium battery pack 6S (22.2V, 10Ah) | Primary power | High capacity for compute |
| BMS board | Battery protection | Under/overvoltage, overcurrent |
| Buck converter (22V → 19V) | Jetson power | Jetson requires 19V |
| Buck converter (22V → 12V) | Motor rail | Motors at 12V |
| Buck converter (22V → 5V) | Peripheral rail | Camera, IMU, sensors |
| Dual fan array (12V) | Jetson thermal management | Required — 15W+ TDP |
| Wi-Fi 6 router module | Local wireless network | Enables remote telemetry |

---

## Opening in NexusSim

1. Open NexusSim.
2. Click **Open Project**.
3. Navigate to `examples/jetson-orin-rover/`.
4. Open the project.

---

## Power and Thermal Concerns

This is the most important aspect of the Jetson Orin rover design.

### Thermal

The Jetson Orin NX has a TDP of 10–25W depending on operating mode. NexusSim validates:

- Fan must be present in the compute layer with adequate airflow clearance.
- Motor controllers generate heat under load — keep clear of Jetson.
- Battery must not be adjacent to high-heat zones.

Expected thermal warnings without proper placement:
```
Error: Jetson Orin compute board detected without active cooling component.
Warning: TB6612FNG motor controller is adjacent to Jetson thermal zone.
Warning: Battery in compute layer — heat proximity risk.
```

### Power

Three separate power rails from the same 6S battery:

| Rail | Voltage | Consumers | Expected Load |
|---|---|---|---|
| Jetson rail | 19V | Jetson Orin NX | 10–25W |
| Motor rail | 12V | 4× DC motors | 8A continuous, 20A peak stall |
| Peripheral rail | 5V | Camera, LiDAR, IMU, fan | 4A |

Expected power warnings:
```
Warning: Motor stall current (20A peak) exceeds buck converter peak rating — add current limiting.
Info: BMS protects against battery overdischarge.
```

---

## LiDAR and Camera Placement

### RPLiDAR A3

- Must be in the **external/top** zone
- Requires 360° clear arc — no overhead obstructions
- Must not be obstructed by antenna, fan, or camera arm

Expected physical warning if obstructed:
```
Warning: LiDAR requires 360° clearance — detected obstruction in external zone.
```

### Depth Camera

- Must be in the **front** zone
- Must face forward (0° relative to chassis forward direction)
- Should not be occluded by bumper, arm, or chassis edge

---

## Network Topology

The Jetson Orin rover creates an onboard Wi-Fi network:
- Wi-Fi router (access point) in the external zone
- Jetson Orin connects as client
- Remote operator laptop connects over Wi-Fi

NexusSim network topology shows:
- 1 virtual wireless network (192.168.10.0/24)
- Jetson: 192.168.10.10
- Router: 192.168.10.1 (gateway)
- Telemetry port: 8765

---

## Runtime Simulation Expectations

The simulation shows:
- Motor controller output: 0V (stopped)
- Depth camera: connected, not streaming (stream pending simulation support)
- LiDAR: connected, not scanning (scan pending simulation support)
- IMU: connected, reading 0g acceleration (static)
- Jetson board: powered, GPU idle

---

## Expected Problems Panel Results

| Severity | Category | Message |
|---|---|---|
| Error | thermal | Jetson Orin requires active cooling — no fan detected in compute layer. *(if fan missing)* |
| Warning | thermal | Motor controllers adjacent to Jetson thermal zone. |
| Warning | power | Motor stall current exceeds 12V buck converter peak rating. |
| Warning | physical_layout | LiDAR mount zone has overhead obstruction. *(if blocked)* |
| Info | physical_layout | Depth camera is in forward-facing zone — FOV check passed. |
| Info | physical_layout | Battery at base layer — CoG check passed. |

---

## Current Availability Status

| Feature | Status |
|---|---|
| Project files in examples/ | ✅ Available |
| Hardware Topology view | ✅ Reads project file |
| Physical Layout view with thermal zones | ✅ Reads project file |
| Problems Panel | ✅ Live daemon validation |
| Network Topology view | ✅ Live daemon data |
| LiDAR simulation | ❌ Pending |
| Depth camera simulation | ❌ Pending |
| GPU utilization simulation | ❌ Pending |
| Schematic export | ❌ Pending |

---

## Key Learning Points

- **Thermal first:** Jetson Orin thermal management is non-negotiable. Always validate before finalizing placement.
- **Power rails:** Separate compute, motor, and peripheral rails from the same battery to avoid noise and voltage drop under motor load.
- **LiDAR clearance:** Treat LiDAR as a sacred zone — nothing above it, nothing within 10cm horizontally.
- **Network planning:** Onboard Wi-Fi router creates a controlled telemetry network, avoiding public Wi-Fi dependency.
- **BMS required:** 6S lithium pack requires BMS for safe operation — always include in the power design.
