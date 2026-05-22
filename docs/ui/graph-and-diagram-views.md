# Graph and Diagram Views

NexusSim provides seven interconnected visualization views. Each view reads from a specific project file and/or daemon command.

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

| View | Purpose | Level of Detail |
|---|---|---|
| **Hardware Topology** | High-level system block diagram — which components exist and how they connect at the logical level | System architecture |
| **Wiring Diagram** | Practical pin-to-pin connection table — which GPIO/pin connects to which sensor/actuator pin | Electrical connections |
| **Schematic Diagram** | Engineering-style circuit schematic with IC symbols, VCC/GND rails, and net labels | Circuit documentation |
| **Physical Layout** | Real-world 2D placement of components in the physical robot/device — layers, zones, field-of-view cones, center of gravity | Mechanical arrangement |
| **Network Topology** | Virtual communication graph — which devices are on which network, IP assignments, gateway paths | Network architecture |
| **Runtime View** | Live simulated hardware state — GPIO values, servo angles, sensor readings, LED states | Real-time simulation |
| **Problems Panel** | Validation output from all C++ engines — electrical, thermal, physical, firmware, network | Diagnostics/errors |

---

## Hardware Topology View

**Source file:** `hardware/topology.json`  
**Daemon command:** `network-topology --json` (read-only, project data)  
**Hook:** `useHardwareTopology`  
**Availability:** Partially available — reads project file; editing via daemon pending

Renders an SVG canvas with:
- Component nodes (boards, sensors, actuators, power, mechanical)
- Net edges (logical connections between pins)
- Pan/zoom navigation
- Validation markers from diagnostics

Empty state: shown when `hardware/topology.json` does not exist or is empty.

---

## Wiring Diagram View

**Source file:** `hardware/schematic.json` (net groupings)  
**Hook:** `useWiringDiagram`  
**Availability:** Partially available — reads project file; grouping from daemon pending

Renders a table grouped by net name, showing all component pins in each net. Identifies voltage mismatch and missing connections.

---

## Schematic Diagram View

**Source file:** `hardware/schematic.json`  
**Hook:** `useSchematic`  
**Availability:** Partially available — reads project file; auto-arrangement logic in frontend

Renders standard IC symbols with:
- VCC/GND power rails
- Bezier wire routing
- Net labels toggle
- Export buttons (PDF/SVG/PNG/BOM) — **pending daemon implementation**

---

## Physical Layout View

**Source file:** `physical/physical-layout.json`  
**Daemon validation command:** `validate-all --json`  
**Hook:** `usePhysicalLayout`  
**Availability:** Available — reads project file, renders 6 layers with validation markers

Layers:
1. Base (wheels, motors, battery)
2. Power (BMS, buck converters)
3. Control (MCU, expansion boards)
4. Compute (SBC, AI boards)
5. Peripherals (sensors, actuators)
6. External (mounting points, service ports)

Shows: field-of-view cones for sensors, center-of-gravity indicator, thermal zone markers.

---

## Network Topology View

**Source file:** `simulation/network.json`  
**Daemon command:** `network-topology --json`  
**Hook:** `useNetworkTopology`  
**Availability:** Available — daemon JSON-native

Renders a tree of virtual networks with nodes (boards, routers, sensors). Highlights unreachable nodes and routing path analysis.

---

## Runtime Simulation View

**Source file:** `simulation/runtime.json`  
**Daemon command:** `runtime-snapshot --json`  
**Hook:** `useRuntimeSimulation`  
**Availability:** Available — daemon JSON-native

Shows live simulated component state:
- MCU GPIO values
- Servo angles
- Ultrasonic distance readings
- LED on/off states
- Battery drain

Simulation controls: Start / Pause / Reset.

---

## Problems Panel

**Source file:** `simulation/diagnostics.json`  
**Daemon command:** `diagnostics --json`  
**Hook:** `useProblems`  
**Availability:** Available — daemon JSON-native

Aggregates all validation results from:
- Electrical engine
- Physical layout engine
- Thermal engine
- Network engine
- Firmware binding engine

Each problem includes: severity, category, message, reason, suggested fix, and affected component/pin/wire references.

---

## Implementation Status

| View | File Read | Daemon Command | Editing | Export |
|---|---|---|---|---|
| Hardware Topology | ✅ | ❌ Pending | ❌ Pending | ❌ Pending |
| Wiring Diagram | ✅ | ❌ Pending | ❌ Pending | ❌ Pending |
| Schematic Diagram | ✅ | ❌ Pending | ❌ Pending | ❌ Pending |
| Physical Layout | ✅ | ✅ (validate-all) | ❌ Pending | ❌ Pending |
| Network Topology | ✅ | ✅ (network-topology) | ❌ Pending | ❌ Pending |
| Runtime Simulation | ✅ | ✅ (runtime-snapshot) | N/A | ❌ Pending |
| Problems Panel | ✅ | ✅ (diagnostics) | N/A | ❌ Pending |
