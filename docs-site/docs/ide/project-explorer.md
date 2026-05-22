---
id: project-explorer
title: Project Explorer
---

# Project Explorer

The Project Explorer shows the workspace files for the active project.

---

## States

| State | What you see |
|---|---|
| No project open | "No project open" with a New Project button |
| Project loading | Loading indicator |
| Project open | Real workspace file tree |
| Error | Error message with the failure reason |

---

## Workspace Structure

A NexusSim project workspace has a known structure:

```
MyProject/
├── nexus.project.json       Manifest (id, name, version, timestamps)
├── hardware/
│   ├── topology.json        Hardware component graph
│   └── schematic.json       Electrical netlist / schematic
├── physical/
│   └── physical-layout.json Component 2D placement
├── firmware/                Firmware source folders (PlatformIO / CMake)
├── simulation/
│   ├── runtime.json         Runtime state snapshot
│   ├── network.json         Virtual network topology
│   └── diagnostics.json     Cached diagnostics from last validation
├── components/
│   └── local-components.json Project-local component definitions
└── plugins/
    └── enabled-plugins.json  Enabled plugin list
```

---

## Clicking Files

Clicking a file in the tree opens its corresponding editor tab:

| File | Opens |
|---|---|
| `hardware/topology.json` | Hardware Topology Editor |
| `hardware/schematic.json` | Schematic Editor |
| `physical/physical-layout.json` | Physical Layout Editor |
| `simulation/runtime.json` | Runtime Simulation Editor |
| `simulation/network.json` | Network Topology Editor |
| `simulation/diagnostics.json` | Problems Panel |
| Firmware source | Firmware Editor |

---

## Validation Status Badges

Each file/folder can show a colored badge:
- Green check — no problems
- Yellow triangle + count — warnings
- Red circle + count — errors

These badges are driven by the DiagnosticsEngine result, not hardcoded values.

---

## Status: Pending Real File Tree

> The current Project Explorer renders a **static tree** based on the expected project structure. Wiring it to the actual filesystem (via `read_project_tree` Tauri command) is a pending task.
>
> File names shown are the standard NexusSim workspace filenames. The tree is structurally correct but does not reflect actual file presence yet.
