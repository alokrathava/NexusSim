---
id: create-project
title: Create a Project
---

# Create a Project

NexusSim projects are local folders managed by the C++ Project Engine.

---

## Step 1 — Open NexusSim

Launch the desktop app. The IDE shell opens with **No Project Open** in the central editor area.

You will see:
- Activity bar (left side icons)
- Project Explorer showing "No project open"
- Central area with New Project / Open Project actions
- Status bar showing daemon health

---

## Step 2 — New Project Wizard

Click **New Project** (in the central empty state or **File > New Project**).

The 6-step wizard opens:

| Step | What you configure |
|---|---|
| 1 — Select Template | Blank, ESP32 Starter, Robot, IoT Node, etc. |
| 2 — Configure Project | Name, Package ID, Location (Browse button) |
| 3 — Configure Hardware | Primary board, sensors, actuators |
| 4 — Configure Firmware | Framework (PlatformIO / CMake / Arduino), language |
| 5 — Toolchain Check | Verify required tools are installed |
| 6 — Summary & Create | Review and confirm |

Click **Create Project** on the last step.

---

## What Happens on Create

The wizard calls:

```
nexussim_daemon create-project <parent-dir> <name> --json
```

The C++ `ProjectEngine` creates:

```
MyProject/
├── nexus.project.json          Project manifest
├── hardware/
│   ├── topology.json           Hardware graph
│   └── schematic.json          Electrical schematic
├── physical/
│   └── physical-layout.json    2D physical layout
├── firmware/                   Firmware source files
├── simulation/
│   ├── runtime.json            Simulation state
│   ├── network.json            Network topology
│   └── diagnostics.json        Cached diagnostics
├── components/
│   └── local-components.json   Project-local component defs
└── plugins/
    └── enabled-plugins.json    Plugin list
```

---

## Step 3 — IDE Opens with Your Project

After creation:
- Project Explorer shows real project files
- Hardware Topology, Physical Layout, and other editors become active
- Status bar shows project name and daemon status
- Problems Panel runs initial validation

---

## Open an Existing Project

**File > Open Project…** → native folder picker → select a folder containing `nexus.project.json`.

The daemon validates the manifest and returns workspace paths to the IDE.

---

## Project Location

Pick a location outside the NexusSim repo. Recommended:

```
D:/Projects/NexusSim/MyProject     (Windows)
~/Projects/nexussim/MyProject       (macOS / Linux)
```

Do not create projects inside the NexusSim install or source folder.
