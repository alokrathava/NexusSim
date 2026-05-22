---
id: project-workspace
title: Project Workspace Format
---

# Project Workspace Format

Every NexusSim project is a local folder with a defined structure managed by the C++ `ProjectEngine`.

---

## Root Manifest — `nexus.project.json`

```json
{
  "schemaVersion": "0.1.0",
  "project": {
    "id": "550e8400-e29b-41d4-a716-446655440000",
    "name": "Smart Robot Car",
    "version": "0.1.0",
    "createdAt": "2026-01-01T00:00:00.000Z",
    "updatedAt": "2026-01-01T00:00:00.000Z"
  },
  "hardwareGraph": { "nodes": [], "connections": [] },
  "physicalLayout": { "zones": [], "placements": [] },
  "firmware": { "bindings": [] },
  "simulation": { "defaultScenario": "default", "scenarios": [] },
  "metadata": {
    "generator": "nexussim-project-engine",
    "generatorVersion": "0.1.0"
  }
}
```

---

## Directory Layout

```
MyProject/
├── nexus.project.json             Source of truth — opened by ProjectEngine
├── hardware/
│   ├── topology.json              HardwareGraphEngine — nodes and wires
│   └── schematic.json             ElectricalEngine — nets and components
├── physical/
│   └── physical-layout.json       PhysicalLayoutEngine — 2D zones and placements
├── firmware/
│   └── <target>/                  Firmware project (PlatformIO / CMake)
│       ├── platformio.ini
│       └── src/main.cpp
├── simulation/
│   ├── runtime.json               SimulationRuntimeEngine — GPIO/PWM/sensor state
│   ├── network.json               NetworkEngine — virtual networks and nodes
│   └── diagnostics.json           DiagnosticsEngine — cached problem list
├── components/
│   └── local-components.json      Project-local component definitions
└── plugins/
    └── enabled-plugins.json       Enabled plugin list
```

---

## Read vs Write Rules

| Operation | Who does it |
|---|---|
| Create / write any file | C++ daemon (never TypeScript) |
| Read workspace files | Tauri `read_project_file` (path-traversal safe) |
| Validate manifest | C++ daemon `validate-project --json` |
| Update topology | C++ daemon `HardwareGraphEngine` commands |
| Update diagnostics | C++ daemon `validate-all --json` |

---

## Schema Location

Schemas for all workspace files are in `packages/schema/`. The daemon validates against them on `open-project` and `validate-project`.

---

## Import / Export

Projects can be exported as `.nxs` archives via the `ImportExportEngine`:

```
export-project <project-path> <archive.nxs>
import-project <archive.nxs> <target-parent-dir>
```

`.nxs` files are directory archives — all workspace files preserved, no binary blobs.
