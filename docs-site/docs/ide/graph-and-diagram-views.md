---
id: graph-and-diagram-views
title: Graph and Diagram Views
sidebar_label: Graph & Diagram Views
---

# Graph and Diagram Views

NexusSim provides seven visualization views. Each view reads from a specific project file and/or daemon command.

---

## View-to-Data Map

```mermaid
flowchart TD
    PROJECT["NexusSim Project"]
    TOPOLOGY["hardware/topology.json"]
    SCHEMATIC["hardware/schematic.json"]
    PHYSICAL["physical/physical-layout.json"]
    NETWORK["simulation/network.json"]
    RUNTIME["simulation/runtime.json"]
    DIAGNOSTICS["simulation/diagnostics.json"]

    HARDWARE_VIEW["Hardware Topology View"]
    WIRING_VIEW["Wiring Diagram View"]
    SCHEMATIC_VIEW["Schematic Diagram View"]
    PHYSICAL_VIEW["Physical Layout View"]
    NETWORK_VIEW["Network Topology View"]
    RUNTIME_VIEW["Runtime Simulation View"]
    PROBLEMS_VIEW["Problems Panel"]

    PROJECT --> TOPOLOGY --> HARDWARE_VIEW
    PROJECT --> SCHEMATIC --> WIRING_VIEW
    SCHEMATIC --> SCHEMATIC_VIEW
    PROJECT --> PHYSICAL --> PHYSICAL_VIEW
    PROJECT --> NETWORK --> NETWORK_VIEW
    PROJECT --> RUNTIME --> RUNTIME_VIEW
    PROJECT --> DIAGNOSTICS --> PROBLEMS_VIEW
```

---

## How to Read NexusSim Diagrams

| View | What it shows | Level |
|---|---|---|
| **Hardware Topology** | High-level system blocks and logical connections | System architecture |
| **Wiring Diagram** | Pin-to-pin connection table, net groups | Electrical connections |
| **Schematic Diagram** | Engineering circuit diagram with IC symbols and nets | Circuit documentation |
| **Physical Layout** | 2D component placement, layers, FOV cones, CoG | Mechanical arrangement |
| **Network Topology** | Virtual network graph, IP assignments, routing paths | Network architecture |
| **Runtime View** | Live simulated GPIO, servo, sensor, LED states | Real-time simulation |
| **Problems Panel** | Validation errors/warnings from C++ engines | Diagnostics |

---

## Hardware Topology View

**Source:** `hardware/topology.json`  
**Hook:** `useHardwareTopology`  
**Availability:** Partially available

Renders an SVG canvas with component nodes and net edges. Pan/zoom navigation is built in. Validation markers appear when diagnostics reference specific nodes.

Component node types:
- Board (MCU, SBC, development kit)
- Sensor
- Actuator
- Power component (battery, regulator, BMS)
- Driver
- Mechanical (wheel, chassis)
- Network module

---

## Wiring Diagram View

**Source:** `hardware/schematic.json` (net groupings)  
**Hook:** `useWiringDiagram`  
**Availability:** Partially available

Shows all wiring nets in a table format. Each net lists all component pins connected to it, with voltage levels where known. Highlights:
- Voltage mismatch (5V signal into 3.3V pin)
- Floating pins
- Missing ground connections

---

## Schematic Diagram View

**Source:** `hardware/schematic.json`  
**Hook:** `useSchematic`  
**Availability:** Partially available

Engineering-style circuit diagram. Components render as standard IC symbols with pin labels. VCC/GND power rails span the canvas. Nets route as bezier curves with labels.

**Export buttons** (PDF/SVG/PNG/BOM) are visible in the toolbar but show **"Pending implementation"** — daemon export commands are not yet available.

---

## Physical Layout View

**Source:** `physical/physical-layout.json`  
**Daemon command:** `validate-all --json`  
**Hook:** `usePhysicalLayout`  
**Availability:** Available

Six-layer 2D layout view:

| Layer | Contains |
|---|---|
| Base | Wheels, motors, battery |
| Power | BMS, buck converters, protection |
| Control | MCU, expansion boards, wiring hub |
| Compute | SBC, AI boards, routers |
| Peripherals | Sensors, actuators, cameras, LEDs |
| External | Ports, mounts, service access |

Additional overlays:
- **FOV cones** — field of view for sensors and cameras
- **Center of gravity** — balance indicator
- **Thermal zones** — heat source proximity markers
- **Validation markers** — placement issues from C++ Physical Layout Engine

---

## Network Topology View

**Source:** `simulation/network.json`  
**Daemon command:** `network-topology --json`  
**Hook:** `useNetworkTopology`  
**Availability:** Available

Tree visualization of virtual networks and connected nodes. Each node shows IP address, interface, and connection status. Path resolver checks connectivity between any two nodes with latency estimation.

---

## Runtime Simulation View

**Source:** `simulation/runtime.json`  
**Daemon command:** `runtime-snapshot --json`  
**Hook:** `useRuntimeSimulation`  
**Availability:** Available

Live view of simulated component state. Component cards show:
- MCU GPIO pin values
- Servo target angle (degrees)
- Ultrasonic sensor distance (cm)
- LED on/off and brightness
- Battery charge percentage
- Motor speed and direction

Simulation controls: Start / Pause / Reset.

Sensor injection panel allows setting simulated input values during runtime.

---

## Problems Panel

**Source:** `simulation/diagnostics.json`  
**Daemon command:** `diagnostics --json`  
**Hook:** `useProblems`  
**Availability:** Available

Aggregated validation output from all C++ engines.

Problem categories:
- `electrical` — voltage mismatch, overcurrent, missing resistor
- `thermal` — heat source proximity, regulator heat risk, fan issues
- `physical_layout` — placement, FOV, clearance, CoG
- `network` — unreachable nodes, IP conflicts
- `firmware_binding` — code references unconnected pins
- `power` — battery insufficient, rail overload
- `simulation` — runtime constraint violations

Severity levels: Error, Warning, Info, Hint.

Filter and search controls narrow the list by severity, category, or keyword.

---

## Implementation Status

| View | File Read | Daemon Command | Editing | Export |
|---|---|---|---|---|
| Hardware Topology | ✅ Available | ❌ Pending | ❌ Pending | ❌ Pending |
| Wiring Diagram | ✅ Available | ❌ Pending | ❌ Pending | ❌ Pending |
| Schematic Diagram | ✅ Available | ❌ Pending | ❌ Pending | ❌ Pending |
| Physical Layout | ✅ Available | ✅ validate-all | ❌ Pending | ❌ Pending |
| Network Topology | ✅ Available | ✅ network-topology | ❌ Pending | ❌ Pending |
| Runtime Simulation | ✅ Available | ✅ runtime-snapshot | N/A | ❌ Pending |
| Problems Panel | ✅ Available | ✅ diagnostics | N/A | ❌ Pending |

---

## Adding Project Data for Diagram Views

Diagram views read from project files. To populate a view with real data, the corresponding project file must exist and be valid.

Example: To see something in the Physical Layout view, `physical/physical-layout.json` must exist in the project folder with at least one `placement` entry.

Project files are managed by the C++ daemon engines. Editing via UI canvas is planned for a future release.
