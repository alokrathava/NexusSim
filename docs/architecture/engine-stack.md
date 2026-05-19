# NexusSim Engine Stack Architecture

## Overview

NexusSim runs a local C++ daemon that owns all simulation, validation, and project truth. The desktop IDE connects to the daemon via a Tauri/Rust bridge; AI agents connect via the MCP server engine.

## Engine Stack Diagram

```mermaid
flowchart TD
    IDE["NexusSim Desktop IDE\n(Tauri + React + TypeScript)"]
    BRIDGE["Tauri / Rust Bridge\n(secure native process)"]
    DAEMON["Local C++ Simulation Daemon\nnexussim_daemon"]

    PROJECT["ProjectEngine\nsrc/project/"]
    REGISTRY["ComponentRegistryEngine\nsrc/registry/"]
    ELECTRICAL["ElectricalEngine\nsrc/electrical/"]
    POWER["PowerEngine\nsrc/power/"]
    PHYSICAL["PhysicalLayoutEngine\nsrc/physical/"]
    DIAGNOSTICS["DiagnosticsEngine\nsrc/diagnostics/"]
    FIRMWARE["FirmwareEngine\nsrc/firmware/"]
    RUNTIME["SimulationRuntime\nsrc/simulation/"]
    NETWORK["NetworkEngine\nsrc/network/"]
    PLUGINS["PluginEngine\nsrc/plugin/"]
    MCP["McpServerEngine\nsrc/mcp/"]
    IMPORTEXPORT["ImportExportEngine\nsrc/importexport/"]

    WORKSPACE["Local Project Workspace\nnexus.project.json + subdirs"]
    GITHUB["GitHub Actions CI"]
    AGENTS["AI Coding Agents\n(Claude, Cursor, etc.)"]

    IDE --> BRIDGE
    BRIDGE --> DAEMON
    DAEMON --> PROJECT
    DAEMON --> REGISTRY
    DAEMON --> ELECTRICAL
    DAEMON --> POWER
    DAEMON --> PHYSICAL
    DAEMON --> DIAGNOSTICS
    DAEMON --> FIRMWARE
    DAEMON --> RUNTIME
    DAEMON --> NETWORK
    DAEMON --> PLUGINS
    DAEMON --> MCP
    DAEMON --> IMPORTEXPORT

    PROJECT --> WORKSPACE
    REGISTRY --> ELECTRICAL
    REGISTRY --> POWER
    REGISTRY --> PHYSICAL
    REGISTRY --> RUNTIME
    ELECTRICAL --> POWER
    ELECTRICAL --> RUNTIME
    POWER --> PHYSICAL
    FIRMWARE --> RUNTIME
    NETWORK --> RUNTIME

    MCP --> AGENTS
    GITHUB --> DAEMON
```

## Engine Ownership Table

| Engine | Source | Owns | Language |
|---|---|---|---|
| ProjectEngine | `src/project/` | Project workspace, manifest, create/open/save | C++ |
| ComponentRegistryEngine | `src/registry/` | Component definitions, search, validation | C++ |
| ElectricalEngine | `src/electrical/` | Schematic, topology, nets, electrical validation | C++ |
| PowerEngine | `src/power/` | Voltage rails, current analysis, runtime estimates | C++ |
| PhysicalLayoutEngine | `src/physical/` | 2D zone/placement layout, CoG checks | C++ |
| DiagnosticsEngine | `src/diagnostics/` | Central aggregator, dedup, persistence | C++ |
| FirmwareEngine | `src/firmware/` | Framework detection, safe build plans | C++ |
| SimulationRuntime | `src/simulation/` | Deterministic clock, GPIO, virtual component state | C++ |
| NetworkEngine | `src/network/` | Virtual network topology, IP validation, BFS paths | C++ |
| PluginEngine | `src/plugin/` | Manifest discovery, compat, data contributions | C++ |
| McpServerEngine | `src/mcp/` | AI agent tools/resources, path safety | C++ |
| ImportExportEngine | `src/importexport/` | Archive export/import, path traversal protection | C++ |

## Architecture Rules

1. **C++ owns all engine logic.** No authoritative simulation, validation, or project state in TypeScript.
2. **ProjectEngine is the path authority.** All engines resolve project-relative paths through project root, not CWD.
3. **ComponentRegistryEngine is the component authority.** No engine hardcodes component metadata.
4. **DiagnosticsEngine is the aggregation authority.** All structured diagnostics flow through it.
5. **Simulation state must not live in React.** The SimulationRuntime owns all runtime state.
6. **McpServerEngine mediates AI access.** No direct filesystem access by AI agents.
7. **ImportExportEngine enforces path containment.** No files escape the project root boundary.
8. **PluginEngine contributes data only.** No arbitrary plugin code execution in this phase.

## Data Flow: Validation Pipeline

```
User adds component
      ↓
ElectricalEngine.addComponent()
      ↓
ElectricalEngine.validate() → ElectricalDiagnostic[]
      ↓
PowerEngine.validate()      → PowerDiagnostic[]
      ↓
PhysicalLayoutEngine.validate() → Diagnostic[]
      ↓
DiagnosticsEngine.addDiagnostics()
      ↓
DiagnosticsEngine.save()    → simulation/diagnostics.json
      ↓
Problems Panel reads DiagnosticsEngine
```

## Data Flow: Simulation

```
ProjectEngine.loadProject()
      ↓
ElectricalEngine.loadProject() — loads nets/topology
      ↓
SimulationRuntime.loadProject() — loads runtime.json
      ↓
SimulationRuntime.start()
      ↓
SimulationRuntime.setDigitalPin() / injectSensorValue()
      ↓
Virtual GPIO propagates through nets → LED/servo/motor state
      ↓
SimulationRuntime.snapshot() → RuntimeStateSnapshot
      ↓
UI renders virtual controls / serial monitor
```

## Project Directory Layout

```
<project>/
  nexus.project.json           ← ProjectEngine authority
  hardware/
    schematic.json             ← ElectricalEngine authority
    topology.json              ← ElectricalEngine authority
  physical/
    physical-layout.json       ← PhysicalLayoutEngine authority
  simulation/
    runtime.json               ← SimulationRuntime authority
    network.json               ← NetworkEngine authority
    diagnostics.json           ← DiagnosticsEngine authority
  firmware/
    <fw-project>/              ← FirmwareEngine scans
  components/                  ← local component overrides
  plugins/                     ← PluginEngine manifest roots
  assets/                      ← static assets
```
