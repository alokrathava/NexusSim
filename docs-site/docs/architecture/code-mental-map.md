---
id: code-mental-map
title: Code Mental Map
---

# Code Mental Map

This document explains how NexusSim's layers fit together at runtime. For the full diagram source, see also [`docs/architecture/code-mental-map.md`](https://github.com/nexussim/nexussim/blob/master/docs/architecture/code-mental-map.md) in the repository.

---

## Runtime Architecture

```mermaid
flowchart TD
    USER["Developer"]
    IDE["NexusSim Desktop IDE\n(React + TypeScript)"]
    STORE["UI / Project State Stores\n(Zustand)"]
    ADAPTER["TypeScript Daemon Adapter\n(services/daemon/)"]
    TAURI["Tauri Rust Bridge\n(src-tauri/commands.rs)"]
    DAEMON["nexussim_daemon\n(C++ CLI binary)"]
    ENGINES["C++ Engine Stack\n(12 engines)"]
    WORKSPACE["Local Project Workspace\n(nexus.project.json + subdirs)"]

    USER --> IDE
    IDE --> STORE
    IDE --> ADAPTER
    ADAPTER --> TAURI
    TAURI --> DAEMON
    DAEMON --> ENGINES
    ENGINES --> WORKSPACE
    WORKSPACE --> ENGINES
    ENGINES --> DAEMON
    DAEMON --> TAURI
    TAURI --> ADAPTER
    ADAPTER --> STORE
    STORE --> IDE
```

---

## Project Creation Flow

```mermaid
sequenceDiagram
    participant W as NewProjectWizard (UI)
    participant A as daemonCommands.ts
    participant T as Tauri Rust Bridge
    participant D as nexussim_daemon
    participant PE as ProjectEngine (C++)
    participant FS as Local Filesystem

    W->>A: createProject(parentDir, name)
    A->>T: invoke("invoke_daemon", {..., jsonMode:true})
    T->>D: spawn nexussim_daemon create-project --json
    D->>PE: ProjectEngine::create()
    PE->>FS: Create workspace files
    FS-->>PE: OK
    PE-->>D: CreateProjectResult JSON
    D-->>T: DaemonResult envelope
    T-->>A: DaemonResponse
    A-->>W: DaemonResult<CreateProjectData>
    W->>W: storeOpenProject(path, name)
```

---

## Read vs Write Boundary

**The UI never writes project files directly.**

```mermaid
flowchart LR
    UI["React UI"]

    subgraph READS["Safe Reads (read_project_file)"]
        R["topology.json · schematic.json\nphysical-layout.json · firmware/"]
    end

    subgraph WRITES["Daemon Mutations Only"]
        W["create-project · validate-all\nruntime-start · export-project"]
    end

    FILES["Project Workspace Files"]

    UI --> READS --> FILES
    UI --> WRITES -->|"via C++ engines"| FILES
```

---

## Panel Hydration Sources

| Panel | Source | Status |
|---|---|---|
| Project Explorer | `read_project_tree` (filesystem) | ⏳ Pending |
| Problems Panel | `validate-all --json` / `diagnostics-summary` | ✅ Wired |
| Runtime Simulation | `runtime-snapshot --json` | ✅ Wired |
| Network Topology | `network-topology --json` | ✅ Wired |
| Hardware Topology | `hardware/topology.json` via `read_project_file` | ⏳ Pending |
| Physical Layout | `physical/physical-layout.json` | ⏳ Pending |
| Power Analysis | `analyze-power` (not yet JSON-native) | ⏳ Pending |
| Component Library | `list-components` (not yet JSON-native) | ⏳ Pending |
| Toolchains | `detect_toolchains` Tauri command | ✅ Wired |

---

## Mock Retirement Status

| Mock Source | Status |
|---|---|
| `MOCK_RECENT` (fake recent projects) | ✅ Removed |
| `MOCK_TOOLCHAINS` (fake toolchain list) | ✅ Removed |
| WelcomeScreen pre-project launcher | ✅ Retired → EmptyIdeState |
| `openEditorTabs` pre-opened | ✅ Fixed → starts empty |
| `buildProjectTree()` static tree | ⏳ Pending real tree |
| `daemonMocks.ts` | ⏳ Isolated behind `VITE_MOCK_DAEMON=true` |

---

## Key File Locations

```
apps/desktop/src/
  app/IDEShell.tsx              IDE shell — always rendered
  App.tsx                       Always renders IDEShell
  features/welcome/
    EmptyIdeState.tsx           Empty state inside EditorArea
  features/new-project-wizard/
    NewProjectWizard.tsx        6-step creation wizard
  features/project/
    ProjectPanel.tsx            File tree (static → real pending)
  services/daemon/
    daemonClient.ts             Tauri invoke wrapper
    daemonCommands.ts           Typed daemon command adapters
    daemonMocks.ts              Dev/test mock data (VITE_MOCK_DAEMON)
  services/
    tauriNative.ts              pick_folder, detect_toolchains, read_project_file
  stores/
    project-store.ts            activeProjectPath, recentProjects (real)
    ui-store.ts                 Layout state, newProjectWizardOpen

apps/desktop/src-tauri/
  main.rs                       Tauri builder, plugin + command registration
  commands.rs                   invoke_daemon, pick_folder, detect_toolchains, read_project_file

daemon/
  src/                          C++ engine implementations
  include/nexussim/             C++ engine headers
```
