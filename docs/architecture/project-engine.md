# ProjectEngine Architecture

## Overview

`ProjectEngine` is the foundational C++ engine in the NexusSim daemon. It owns
local project truth: workspace paths, on-disk folder layout, and the in-memory
project manifest. All other engines depend on `ProjectEngine` for file paths and
workspace context — they must not duplicate this logic.

---

## Responsibilities

| Responsibility | Owned by |
|---|---|
| Create project workspace on disk | `ProjectEngine` |
| Open and load an existing project | `ProjectEngine` |
| Validate project structure and manifest | `ProjectEngine` |
| Save manifest (updating `modifiedAt`) | `ProjectEngine` |
| Resolve workspace file paths | `ProjectEngine` |
| Hardware graph nodes and connections | `HardwareGraphEngine` |
| Physical placement data | `PhysicalLayoutEngine` |
| Simulation state | `SimulationRuntimeEngine` |
| Diagnostics/problems list | `DiagnosticsEngine` |

---

## Workspace Structure

```text
<project-root>/
├── nexus.project.json               # Project manifest (authoritative metadata)
│
├── hardware/
│   ├── topology.json                # Hardware graph (HardwareGraphEngine)
│   └── schematic.json               # Electrical schematic (ElectricalPowerEngine)
│
├── physical/
│   └── physical-layout.json         # Physical layout (PhysicalLayoutEngine)
│
├── firmware/                        # Firmware source files (managed externally)
│
├── simulation/
│   ├── runtime.json                 # Simulation state (SimulationRuntimeEngine)
│   └── diagnostics.json             # Diagnostics cache (DiagnosticsEngine)
│
├── components/
│   └── local-components.json        # Project-local component overrides
│
├── plugins/
│   └── enabled-plugins.json         # Enabled plugin list (PluginEngine — future)
│
├── assets/                          # Images, 3D models, other binary assets
├── logs/                            # Runtime log files
└── .nexussim/
    └── cache/                       # Build and analysis cache
```

---

## Project Manifest (`nexus.project.json`)

Minimal schema (see `packages/schema/schemas/project.schema.json` for full schema):

```json
{
  "schemaVersion": "0.1.0",
  "project": {
    "id":         "<uuid-v4>",
    "name":       "My Robot",
    "version":    "0.1.0",
    "createdAt":  "2026-01-01T00:00:00.000Z",
    "modifiedAt": "2026-01-01T00:00:00.000Z"
  },
  "hardwareGraph":  { "nodes": [], "connections": [] },
  "physicalLayout": { "zones": [], "placements": [] },
  "firmware":       { "bindings": [] },
  "simulation":     { "defaultScenario": "default", "timeScale": 1.0 },
  "metadata": {
    "generator":        "nexussim-project-engine",
    "generatorVersion": "0.1.0"
  }
}
```

Hardware graph, physical layout, firmware, and simulation payloads in the
manifest are owned by their respective engines. `ProjectEngine` only reads
and writes the `project` and top-level metadata sections.

---

## C++ API

```cpp
namespace nexussim::project {

class ProjectEngine {
public:
  // Path resolution (no I/O)
  Result<ProjectWorkspace> resolveProjectPaths(const string& rootDir) const;

  // Workspace creation (idempotent)
  Result<bool> ensureWorkspaceDirs(const ProjectWorkspace&) const;

  // In-memory manifest helpers
  ProjectManifest createDefaultManifest(const string& name,
                                        const string& projectId = "") const;
  Result<bool>    validateManifest(const ProjectManifest&) const;

  // Full lifecycle (filesystem I/O)
  ProjectResult           createProject(const CreateProjectRequest&) const;
  ProjectResult           openProject(const fs::path& projectPath) const;
  ProjectValidationResult validateProject(const fs::path& projectPath) const;
  Result<bool>            saveProject(const ProjectWorkspace&,
                                      ProjectManifest& manifest) const;
};

} // namespace nexussim::project
```

### Error Codes

| Code | Trigger |
|---|---|
| `INVALID_PROJECT_NAME` | Name is empty, whitespace-only, or contains forbidden filesystem characters |
| `INVALID_PROJECT_DIRECTORY` | Directory path is empty or cannot be resolved |
| `PROJECT_ALREADY_EXISTS` | Target directory already exists when `createProject` is called |
| `PROJECT_NOT_FOUND` | Directory does not exist when `openProject` is called |
| `MANIFEST_NOT_FOUND` | `nexus.project.json` missing when opening |
| `MANIFEST_PARSE_FAILED` | JSON is malformed or missing required fields |
| `MANIFEST_VALIDATION_FAILED` | In-memory manifest fails field validation rules |
| `MANIFEST_WRITE_FAILED` | Cannot write `nexus.project.json` to disk |
| `WORKSPACE_DIR_CREATE_FAILED` | `create_directories` fails for a workspace path |

---

## Architecture Diagram

```mermaid
flowchart TD
    IDE[NexusSim Desktop IDE]
    DAEMON[Local C++ Simulation Daemon]
    PROJECT[ProjectEngine]

    GRAPH[HardwareGraphEngine]
    ELECTRICAL[ElectricalPowerEngine]
    PHYSICAL[PhysicalLayoutEngine]
    RUNTIME[SimulationRuntimeEngine]
    DIAG[DiagnosticsEngine]
    THERMAL[ThermalCoolingEngine]
    TOOLCHAIN[ToolchainEngine]
    INFERENCE[CodeHardwareInferenceEngine]
    PLUGIN[PluginEngine — Future]

    DISK[(Local Project Workspace)]

    IDE --> DAEMON
    DAEMON --> PROJECT
    PROJECT --> DISK

    GRAPH      --> PROJECT
    ELECTRICAL --> PROJECT
    PHYSICAL   --> PROJECT
    RUNTIME    --> PROJECT
    DIAG       --> PROJECT
    THERMAL    --> PROJECT
    TOOLCHAIN  --> PROJECT
    INFERENCE  --> PROJECT
    PLUGIN     --> PROJECT
```

---

## Validation Rules

### Manifest field rules

| Field | Rule |
|---|---|
| `schemaVersion` | Non-empty semver `\d+\.\d+\.\d+(-[a-z0-9.-]+)?` |
| `project.id` | Matches `^[a-z0-9][a-z0-9-]*$` (UUID v4 for new projects) |
| `project.name` | Non-empty, max 200 characters |
| `project.version` | Non-empty semver |

### Project structure rules

| Check | Severity |
|---|---|
| Root directory missing | Error — stops validation |
| `nexus.project.json` missing | Error — stops validation |
| Manifest is invalid JSON | Error |
| Manifest missing required fields | Error |
| Required workspace directory missing | Warning |
| Required workspace JSON file missing | Warning |
| Workspace JSON file contains invalid JSON | Error |

---

## UUID Generation

New projects receive a UUID v4 project ID generated from `<random>` (no external
dependency). The ID satisfies the `^[a-z0-9][a-z0-9-]*$` pattern and uniquely
identifies the project across machines.

---

## TypeScript Client

`packages/project-engine` is a TypeScript client wrapper that mirrors the same
workspace structure and manifest shape. It does **not** own project truth — it
delegates authoritative operations to the C++ daemon.

The TypeScript package resolves the same paths as the C++ `resolveProjectPaths`
and is kept in sync with the C++ `ProjectWorkspace` layout.
