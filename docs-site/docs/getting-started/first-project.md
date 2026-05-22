---
id: first-project
title: Your First Project
sidebar_label: Your First Project
---

# Your First Project

This guide walks through creating a complete NexusSim project from scratch using the **ESP32 Smart Distance Gate** — a simple robot gate controlled by an ultrasonic distance sensor.

---

## What You Will Build

| Component | Role |
|---|---|
| ESP32 DevKit | Main microcontroller |
| HC-SR04 ultrasonic sensor | Distance measurement |
| SG90 servo | Gate mechanism |
| LED | Status indicator |
| Push button | Manual override |
| LiPo battery | Power source |
| Buck converter | 5V regulation |

---

## Step 1 — Create the Project

1. Open NexusSim.
2. Click **New Project**.
3. Fill in the wizard:
   - **Name:** `esp32-distance-gate`
   - **Location:** Choose a folder on your machine
   - **Type:** IoT Device
   - **Platform:** ESP32
   - **Initial Components:** Leave empty for now
4. Click **Create Project**.

NexusSim creates the project folder with `nexus.project.json`.

---

## Step 2 — Inspect the Workspace

Open the **Project Explorer** panel.

You will see:
```
esp32-distance-gate/
├── nexus.project.json
├── hardware/
│   ├── topology.json
│   └── schematic.json
├── physical/
│   └── physical-layout.json
├── simulation/
│   ├── runtime.json
│   ├── network.json
│   └── diagnostics.json
└── firmware/
```

The project is a valid but empty workspace. Diagram views will show empty states until you add components.

---

## Step 3 — Review the Hardware Topology

Open the **Hardware Topology** editor.

Since no components have been added via the daemon yet, the canvas is empty.

**What this will show once components are added:**
- ESP32 node
- HC-SR04 node with TRIG/ECHO pins
- SG90 servo node
- LED node
- Power rail (battery → buck converter → ESP32 VIN)
- Ground rail

*Component editing via UI is pending hardware graph mutation support in the daemon.*

---

## Step 4 — Check the Problems Panel

Open the **Problems Panel**.

On a new empty project, the Problems Panel may show:
- No problems (if project structure is valid)
- Missing hardware graph warning (if electrical validation runs on empty graph)

As you add components and wiring, the Problems Panel will populate with validation results.

---

## Step 5 — Review Physical Layout

Open the **Physical Layout** editor.

For a new project, the layout is empty. As components are added, you would place them in the appropriate layers:

| Component | Layer |
|---|---|
| ESP32 | Control |
| HC-SR04 | Peripherals (Front zone) |
| SG90 servo | Peripherals |
| Battery | Base |
| Buck converter | Power |

The Physical Layout Engine validates:
- Battery placement (should be low, centered)
- Sensor direction (HC-SR04 should face forward)
- Thermal clearance
- Cable routing

---

## Step 6 — Run the Simulation

Open the **Runtime Simulation** editor.

Click **Start** to begin the simulation.

For the ESP32 smart gate project, the simulation shows:
- HC-SR04 distance reading (default 100cm)
- Servo angle (default 90°)
- LED state (off)

Use the sensor injection panel to change the ultrasonic distance value and observe the servo angle respond.

---

## What a Complete Project Looks Like

Once fully built out, the ESP32 Smart Distance Gate project validates:

| Check | Engine | Expected |
|---|---|---|
| HC-SR04 ECHO is 5V, ESP32 GPIO is 3.3V | Electrical | Warning: voltage mismatch, add level shifter |
| Battery centered on base layer | Physical | Pass if centered |
| HC-SR04 faces forward | Physical | Pass if in front zone |
| Servo powered from buck converter, not MCU | Electrical | Pass |
| Buck converter regulates 5V from battery | Power | Pass |

---

## Next Steps

- See the [Basic Workflow](/getting-started/basic-workflow) guide for day-to-day project work.
- See the [ESP32 Smart Gate example](/examples/raspberry-pi-camera-robot) for a full worked example with expected validation output.
- Check the [Problems Panel guide](/ide/problems-panel) for understanding validation results.
