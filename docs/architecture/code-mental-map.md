# NexusSim Code Mental Map

A developer's guide to how the codebase fits together at runtime.

---

## 3.1 Product Runtime Map

The full data-flow chain from developer action to filesystem and back.

```mermaid
flowchart TD
    USER["Developer"]
    IDE["NexusSim Desktop IDE\n(React + TypeScript)"]
    STORE["UI / Project State Stores\n(Zustand)"]
    ADAPTER["TypeScript Daemon Adapter\n(apps/desktop/src/services/daemon/)"]
    NATIVE["Tauri Native Commands\n(apps/desktop/src/services/tauriNative.ts)"]
    TAURI["Tauri Rust Bridge\n(src-tauri/commands.rs)"]
    DAEMON["nexussim_daemon\n(C++ CLI binary)"]
    ENGINES["C++ Engine Stack\n(ProjectEngine · GraphEngine · ElectricalEngine\nPhysicalEngine · SimRuntime · DiagnosticsEngine\nPowerEngine · NetworkEngine · FirmwareEngine\nPluginEngine · McpServerEngine · ImportExportEngine)"]
    WORKSPACE["Local Project Workspace\n(nexus.project.json · hardware/ · physical/\nfirmware/ · simulation/ · components/)"]

    USER --> IDE
    IDE --> STORE
    IDE --> ADAPTER
    IDE --> NATIVE
    ADAPTER --> TAURI
    NATIVE --> TAURI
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

## 3.2 Project Creation Flow

```mermaid
sequenceDiagram
    participant W as NewProjectWizard (UI)
    participant A as daemonCommands.ts
    participant T as Tauri Rust Bridge
    participant D as nexussim_daemon
    participant PE as ProjectEngine (C++)
    participant FS as Local Filesystem

    W->>W: User fills wizard (name, location, template)
    W->>A: createProject(parentDir, name)
    A->>T: invoke("invoke_daemon", {command:"create-project", args, jsonMode:true})
    T->>D: spawn nexussim_daemon create-project <dir> <name> --json
    D->>PE: ProjectEngine::create(...)
    PE->>FS: mkdir project/ + write nexus.project.json + subdirs
    FS-->>PE: success
    PE-->>D: CreateProjectResult
    D-->>T: stdout JSON DaemonResult<CreateProjectData>
    T-->>A: DaemonResponse{stdout, exitCode}
    A-->>W: DaemonResult<CreateProjectData>
    W->>W: useProjectStore.openProject(data.projectPath, name)
    W->>W: IDEShell hydrates with new project
```

---

## 3.3 Project Opening Flow

```mermaid
sequenceDiagram
    participant E as EmptyIdeState / MenuBar (UI)
    participant TN as tauriNative.ts
    participant T as Tauri Rust Bridge
    participant A as daemonCommands.ts
    participant D as nexussim_daemon
    participant PE as ProjectEngine (C++)
    participant PS as useProjectStore

    E->>TN: pickFolder()
    TN->>T: invoke("pick_folder", {})
    T->>T: PowerShell FolderBrowserDialog
    T-->>TN: selected path string
    TN-->>E: folderPath
    E->>A: openProject(folderPath)
    A->>T: invoke("invoke_daemon", {command:"open-project", jsonMode:true})
    T->>D: spawn nexussim_daemon open-project <path> --json
    D->>PE: ProjectEngine::open(path)
    PE-->>D: OpenProjectData (manifest + workspace paths)
    D-->>T: JSON DaemonResult<OpenProjectData>
    T-->>A: DaemonResponse
    A-->>E: DaemonResult<OpenProjectData>
    E->>PS: openProject(data.projectPath, data.project.name)
    PS-->>PS: activeProjectPath set → EditorArea switches from EmptyIdeState to tabs
```

---

## 3.4 Read vs Write Boundary

The UI **never writes project files directly**. All mutations route through the daemon.

```mermaid
flowchart LR
    UI["React UI"]

    subgraph READS["Safe Tauri FS Reads (read_project_file)"]
        direction TB
        R1["hardware/topology.json"]
        R2["hardware/schematic.json"]
        R3["physical/physical-layout.json"]
        R4["firmware/ source files"]
    end

    subgraph WRITES["Daemon Mutations Only"]
        direction TB
        W1["create-project"]
        W2["open-project"]
        W3["validate-electrical / validate-all"]
        W4["runtime-start / runtime-tick"]
        W5["export-project / import-project"]
    end

    FILES["Project Workspace Files"]

    UI -->|"read_project_file(root, rel)"| READS
    READS --> FILES
    UI -->|"invokeDaemon(command, args)"| WRITES
    WRITES -->|"daemon writes via C++ engines"| FILES
```

**Rule**: TypeScript may read project workspace files via `read_project_file` (safe, path-traversal checked). TypeScript must never use `fs.writeFile` or equivalent to mutate project state.

---

## 3.5 Panel Hydration Map

Each panel's source of truth. Panels in "Pending" state show a clear label rather than mock data.

| Panel | Source of Truth | Status |
|---|---|---|
| **Project Explorer** | `read_project_tree` Tauri command → real filesystem | ⏳ Pending real file tree |
| **Problems Panel** | `diagnostics-summary --json` → `validate-all --json` | ✅ Wired (JSON-native) |
| **Runtime Simulation** | `runtime-snapshot --json` | ✅ Wired (JSON-native) |
| **Network Topology** | `network-topology --json` | ✅ Wired (JSON-native) |
| **Hardware Topology** | `hardware/topology.json` via `read_project_file` | ⏳ Pending panel wiring |
| **Wiring Diagram** | `hardware/schematic.json` via `read_project_file` | ⏳ Pending panel wiring |
| **Schematic Diagram** | `hardware/schematic.json` via `read_project_file` | ⏳ Pending panel wiring |
| **Physical Layout** | `physical/physical-layout.json` via `read_project_file` | ⏳ Pending panel wiring |
| **Firmware Editor** | `firmware/` files via `read_project_file` | ⏳ Pending panel wiring |
| **Power Analysis** | `analyze-power --json` (not yet JSON-native) | ⏳ Pending daemon JSON flag |
| **Component Library** | `list-components --json` (not yet JSON-native) | ⏳ Pending daemon JSON flag |
| **Toolchain Manager** | `detect_toolchains` Tauri command | ✅ Wired |

---

## 3.6 Mock Retirement Map

Every mock/demo source in the codebase, its replacement, and retirement status.

| Source | File | Purpose | Real Replacement | Status | Blocker |
|---|---|---|---|---|---|
| `MOCK_RECENT` | `stores/project-store.ts` | Fake recent projects | `recentProjects: []` (real from store) | ✅ **Removed** | — |
| `MOCK_TOOLCHAINS` | `features/welcome/WelcomeScreen.tsx` | Fake toolchain list | `detect_toolchains` Tauri command | ✅ **Removed** (WelcomeScreen retired) | — |
| `openEditorTabs` init | `stores/ui-store.ts` | 3 tabs pre-opened | `[]` — tabs open when project loads | ✅ **Fixed** | — |
| `VITE_MOCK_DAEMON=true` | `.env` / `daemonClient.ts` | Mock all daemon calls | Real daemon via Tauri | ⏳ Pending — dev convenience mode | Intentional for browser dev |
| `mocks.*` functions | `services/daemon/daemonMocks.ts` | Mock responses for all commands | Real daemon JSON | ⏳ Pending — isolated behind `isMockMode()` | Keep for browser dev / tests |
| `buildProjectTree()` static | `features/project/ProjectPanel.tsx` | Hardcoded file tree | `read_project_tree` Tauri command | ⏳ Pending | `read_project_tree` not yet implemented |
| Mock diagnostics in hooks | `hooks/useProblems.ts` | Fake problems | `diagnostics-summary --json` | ⏳ Pending per-panel review | — |
| `MOCK_PROJECT_PATH` (implicit) | `WelcomeScreen.tsx` | Hardcoded open path | Tauri `pick_folder` | ✅ **Removed** (screen retired) | — |
| Demo mode routing | `App.tsx` | Show WelcomeScreen | IDEShell always | ✅ **Removed** | — |

### Allowed post-retirement mocks
- `services/daemon/daemonMocks.ts` — test fixtures, ONLY active when `VITE_MOCK_DAEMON=true`
- `__tests__/fixtures/` — test-only fixture data
- `examples/` — real NexusSim project examples (not mock data)

---

## 3.7 C++ Engine Stack Layout

```
daemon/
├── include/nexussim/
│   ├── project/          ProjectEngine
│   ├── graph/            HardwareGraphEngine
│   ├── electrical/       ElectricalEngine
│   ├── physical/         PhysicalLayoutEngine
│   ├── thermal/          ThermalEngine
│   ├── simulation/       SimulationRuntimeEngine
│   ├── diagnostics/      DiagnosticsEngine
│   ├── firmware/         FirmwareEngine
│   ├── network/          NetworkEngine
│   ├── plugin/           PluginEngine
│   ├── mcp/              McpServerEngine
│   └── importexport/     ImportExportEngine
└── src/
    └── (mirrors include/ layout)
```

All engines report health state via `--engines --json`. The UI reads engine count from UIStore (`engineCount / engineTotal`) which is populated by `useDaemonStatus()` at shell mount.
