---
id: how-to-use-nexussim
title: How to Use NexusSim
sidebar_label: How to Use NexusSim
---

# How to Use NexusSim

NexusSim is a local-first desktop IDE for IoT, robotics, embedded Linux, and cyber-physical systems. This guide walks through the IDE from first launch to a working hardware project.

---

## What NexusSim Is

NexusSim is not a circuit simulator in the traditional sense. It is a full hardware-software IDE that integrates:

- Hardware component graph (topology, wiring, schematic)
- Physical layout (2D mechanical arrangement)
- Electrical and thermal validation
- Firmware file management
- Local simulation runtime
- Problems Panel driven by C++ engine diagnostics

Everything runs locally. No account required. No cloud dependency for core workflows.

---

## Step 1 — Open NexusSim

Launch the NexusSim desktop application. The IDE shell opens immediately.

**What you see:**
- Left sidebar (Activity Bar) with panel icons
- Center editor area showing the empty IDE state
- Status bar at the bottom

**Available now.** The IDE shell loads without a project.

---

## Step 2 — Understand the Empty IDE State

When no project is open, the center area shows the empty IDE state with two actions:

- **New Project** — opens the New Project wizard
- **Open Project** — opens a native folder picker

The left panels (Project Explorer, Component Library, etc.) show "No project open" until a project is loaded.

**Available now.**

---

## Step 3 — Create a New Project

Click **New Project** or use the command palette.

The 6-step wizard collects:

1. **Project Name** — your project identifier
2. **Location** — where on disk to create the project folder (Browse button uses native folder picker)
3. **Project Type** — Robot, IoT Device, Embedded Linux, or Bare Metal MCU
4. **Target Platform** — ESP32, Raspberry Pi, Arduino, Custom, etc.
5. **Initial Components** — optional quick-start component selection
6. **Review** — summary before creation

After creation, NexusSim calls the C++ Project Engine to create the workspace and `nexus.project.json`. The IDE loads the new project.

**Available now.** Project Engine creates a valid workspace with the required folder structure.

---

## Step 4 — Open an Existing Project

Click **Open Project** or drag a project folder into the IDE.

The native folder picker opens. Select a folder that contains a valid `nexus.project.json`.

NexusSim validates the project manifest on open.

**Available now.**

---

## Step 5 — Understand the IDE Layout

With a project open, the IDE shows:

| Area | Purpose |
|---|---|
| Activity Bar (left edge) | Switch between panel groups |
| Left Panel | Project Explorer, Component Library, or other panels |
| Editor Area (center) | Active editor or diagram view |
| Status Bar (bottom) | Daemon status, project name, diagnostic counts |

The Activity Bar icons switch between:
- Project Explorer
- Component Library
- Git Panel
- MCP Panel
- Plugin Manager
- Settings

**Available now.**

---

## Step 6 — Inspect Project Files

Open the **Project Explorer** panel (folder icon in Activity Bar).

The tree shows your project workspace files:
- `nexus.project.json` — project manifest
- `hardware/topology.json` — component connections
- `hardware/schematic.json` — circuit schematic
- `physical/physical-layout.json` — 2D arrangement
- `simulation/` — runtime and network state
- `firmware/` — firmware source files

Click any file to open it in the text editor.

**Available now.** Tree reads from disk via Tauri's `read_project_tree` command.

---

## Step 7 — Review Hardware Topology

Open the **Hardware Topology** editor from the editor tabs or command palette.

Shows the system-level component graph: boards, sensors, actuators, power rails, and their logical connections.

**Partially available.** Reads `hardware/topology.json`. Editing via daemon is pending.

---

## Step 8 — Review Wiring Diagram

Open the **Wiring Diagram** editor.

Shows a net-grouped table of all pin-to-pin connections. Voltage mismatch markers are shown when electrical validation finds issues.

**Partially available.** Reads from `hardware/schematic.json`. Net editing via daemon is pending.

---

## Step 9 — Review Schematic Diagram

Open the **Schematic Diagram** editor.

Shows an engineering-style circuit diagram with IC symbols, VCC/GND rails, and net labels.

Export buttons (PDF/SVG/PNG/BOM) are visible in the toolbar but show **Pending implementation** — export commands are not yet available in the daemon.

**Partially available.** Reading and rendering works. Export is pending daemon support.

---

## Step 10 — Review Physical Layout

Open the **Physical Layout** editor.

Shows a 2D layered view of where components are physically placed:
- Base layer (wheels, motors, battery)
- Power layer (BMS, regulators)
- Control layer (MCU, expansion)
- Compute layer (SBC, AI boards)
- Peripherals (sensors, cameras)
- External (ports, mounts)

Validation markers from the C++ Physical Layout Engine highlight placement problems (battery too high, sensor FOV blocked, antenna interference, etc.).

Center-of-gravity indicator shows balance status.

**Available now.** Reads `physical/physical-layout.json`.

---

## Step 11 — Check Problems Panel

Open the **Problems Panel** from the bottom panel tabs.

Shows all validation results from the C++ engines:
- Electrical warnings (voltage mismatch, missing resistor, overcurrent)
- Physical layout warnings (placement, FOV, thermal clearance)
- Firmware binding issues
- Network connectivity problems

Each problem shows: severity, category, message, reason, suggested fix, and affected components.

**Available now.** Powered by `diagnostics --json` daemon command.

---

## Step 12 — Review Runtime Simulation

Open the **Runtime Simulation** editor.

Shows simulated hardware state for each component in the project:
- GPIO values
- Servo angles
- Ultrasonic sensor distance
- LED states
- Battery charge level

Use **Start**, **Pause**, **Reset** controls to drive the simulation.

**Available now.** Powered by `runtime-snapshot --json` daemon command.

---

## Step 13 — Review Network Topology

Open the **Network Topology** editor.

Shows the virtual network graph: which boards/sensors are on which network, IP assignments, and communication paths.

**Available now.** Powered by `network-topology --json` daemon command.

---

## Step 14 — Work with Firmware Files

Open the **Firmware Editor**.

Shows detected firmware files from the project's `firmware/` directory. The editor highlights:
- PlatformIO, Arduino, or CMake projects
- Firmware-to-hardware bindings
- Gutter markers where code references hardware components

**Partially available.** File reading and display works. Firmware build via daemon is experimental.

---

## Step 15 — Understand Pending Implementation Messages

Some panels or buttons show messages like:

- **"Pending daemon JSON support"** — The daemon command exists but does not yet emit structured JSON. The UI shows the honest state rather than fake data.
- **"Pending implementation"** — The feature is planned but not built yet.
- **"No project open"** — A project must be open for this panel to load.

These are intentional, honest states. NexusSim does not show fake or demo data in product builds.

---

## Step 16 — Export/Share

Import/Export functions are **partially available**:

- **Export project** (`export-project`) — exports the project as a `.nxs` archive. Available via daemon CLI.
- **Import project** (`import-project`) — imports a `.nxs` archive. Available via daemon CLI.
- UI import/export buttons — **pending UI integration**.
- Schematic export (PDF/SVG/PNG/BOM) — **pending daemon support**.

---

## Keyboard Shortcuts

| Action | Shortcut |
|---|---|
| Command Palette | `Ctrl+Shift+P` |
| New Project | `Ctrl+Shift+N` |
| Open Project | `Ctrl+O` |
| Toggle Problems Panel | `Ctrl+Shift+M` |

---

## Getting Help

- Check the **Problems Panel** for validation errors with suggested fixes.
- See the [Architecture Guide](/architecture/code-mental-map) to understand how the IDE, Tauri bridge, and C++ daemon connect.
- Report issues at the project repository.
