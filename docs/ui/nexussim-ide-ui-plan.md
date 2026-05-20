# NexusSim IDE UI Plan

The NexusSim desktop IDE is built with Tauri + React + TypeScript.
Its layout and interaction model mirror Android Studio and VS Code — a keyboard-first,
dark-themed, panel-based desktop tool — not a SaaS product or web form.

---

## Shell Structure

```
┌──────────────────────────────────────────────────────────────────────────┐
│ MenuBar (File / Edit / View / Navigate / Run / Tools / Git / Help)       │
├──────────────────────────────────────────────────────────────────────────┤
│ Toolbar (Open | Validate All | Run | Stop | Reset | Board Selector | Git)│
├─────┬────────────────────────────────────────────┬───────────┬───────────┤
│     │ EditorArea (tab bar + active editor canvas)│           │           │
│ A   │                                            │ Inspector │           │
│ c   │  Hardware Topology | Wiring | Schematic…   │  Panel    │           │
│ t   │                                            │           │           │
│ i   │                                            │           │           │
│ v   ├────────────────────────────────────────────┤           │           │
│ i   │ BottomPanel (Problems | Build | Terminal…) │           │           │
│ t   ├────────────────────────────────────────────┘           │           │
│ y   │                                                        │           │
│ B   │                                                        │           │
│ a   │                                                        │           │
│ r   │                                                        │           │
├─────┴────────────────────────────────────────────────────────┴───────────┤
│ StatusBar (Daemon | Engines | Project | Errors | Warnings | Runtime)     │
└──────────────────────────────────────────────────────────────────────────┘
```

---

## Layout Components

| Component          | File                              | Responsibility                                   |
|--------------------|-----------------------------------|--------------------------------------------------|
| `MenuBar`          | `components/layout/MenuBar.tsx`   | Application menu (File/Edit/View…)               |
| `Toolbar`          | `components/layout/Toolbar.tsx`   | Quick actions (validate, run, stop, board select)|
| `ActivityBar`      | `components/layout/ActivityBar.tsx`| Left icon rail — panel switcher                  |
| `LeftPanel`        | `components/layout/LeftPanel.tsx` | Side panel host (project, components, hardware…) |
| `EditorArea`       | `components/layout/EditorArea.tsx`| Tab bar + active editor canvas                   |
| `InspectorPanel`   | `components/layout/InspectorPanel.tsx`| Right inspector (future: per-selection detail)|
| `BottomPanel`      | `components/layout/BottomPanel.tsx`| Problems, Build, Terminal, Git, Daemon Logs      |
| `StatusBar`        | `components/layout/StatusBar.tsx` | Daemon status, error/warning counts, runtime     |
| `IDEShell`         | `app/IDEShell.tsx`                | Root layout; mounts lifecycle hooks              |

---

## Activity Bar Items

| ID           | Icon          | Left Panel Content            | Notes                        |
|--------------|---------------|-------------------------------|------------------------------|
| `project`    | FolderOpen    | `ProjectPanel` (file tree)    | Default open on startup      |
| `components` | Cpu           | `ComponentLibraryPanel`       | Search / filter / detail     |
| `hardware`   | CircuitBoard  | Quick-links to hardware views | Links to editor tabs         |
| `firmware`   | Code2         | Quick-links to firmware views |                              |
| `runtime`    | Play          | Quick-links to runtime views  |                              |
| `network`    | Network       | `NetworkTopologyPanel`        |                              |
| `problems`   | AlertTriangle | `ProblemsPanel`               | Badge = errors + warnings    |
| `plugins`    | Puzzle        | `PluginManagerPanel`          |                              |
| `mcp`        | Bot           | `McpPanel`                    |                              |
| `settings`   | Settings      | Opens `SettingsDialog` overlay|                              |

---

## Editor Tabs

| ID                   | Label              | Component                    | Daemon data                         |
|----------------------|--------------------|------------------------------|-------------------------------------|
| `hardware-topology`  | Hardware Topology  | `HardwareTopologyEditor`     | list-electrical-components, list-nets, validate-electrical |
| `wiring-diagram`     | Wiring Diagram     | `WiringDiagramEditor`        | list-nets, validate-electrical      |
| `schematic`          | Schematic          | `SchematicEditor`            | list-nets                           |
| `physical-layout`    | Physical Layout    | `PhysicalLayoutEditor`       | (mock; future: physical-layout JSON)|
| `power-analysis`     | Power Analysis     | `PowerAnalysisEditor`        | analyze-power, power-report         |
| `firmware`           | Firmware           | `FirmwareEditor`             | detect-firmware, firmware-targets   |
| `runtime-simulation` | Runtime Simulation | `RuntimeSimulationEditor`    | runtime-start, runtime-snapshot     |
| `network-topology`   | Network Topology   | `NetworkTopologyEditor`      | network-topology, validate-network  |
| `diagnostics`        | Diagnostics        | (placeholder → future)       | diagnostics, diagnostics-summary    |

---

## Bottom Panel Tabs

| ID               | Label          | Component / Content          |
|------------------|----------------|------------------------------|
| `problems`       | Problems       | `ProblemsPanel`              |
| `build`          | Build          | Build log output (future)    |
| `terminal`       | Terminal       | Daemon shell output (mock)   |
| `runtime-events` | Runtime Events | Simulation event log (future)|
| `daemon-logs`    | Daemon Logs    | Structured daemon log viewer |
| `git`            | Git            | `GitPanel`                   |

---

## State Model

### UI Store (`stores/ui-store.ts`)

Owns **view state only** — no project truth, no engine state:

- `activeActivity` — which activity bar item is selected
- `leftPanelOpen / rightPanelOpen / bottomPanelOpen` — panel visibility
- `settingsOpen` — settings dialog visibility
- `activeEditorTab / openEditorTabs` — editor tab state
- `activeBottomTab` — bottom panel tab selection
- `daemonStatus` — `checking | ready | degraded | unavailable`
- `engineCount / engineTotal` — engine counts from daemon health
- `diagnosticCounts` — snapshot of error/warning/info/hint counts
- `runtimeStatus` — `idle | running | paused | stopped`

### Project Store (`stores/project-store.ts`)

Owns the **project selection state** (not project data):

- `activeProjectPath` — path of the currently open project
- `activeProjectName` — display name for the status bar
- `recentProjects` — recent project list for the Welcome screen

### Feature hooks

Each feature owns its own local data state via custom hooks that call through the adapter:

- `useHardwareTopology(projectPath)` → topology nodes, edges
- `useProblems()` → diagnostics list + summary
- `useFirmware(projectPath)` → firmware targets, build status
- `useRuntimeSimulation(projectPath)` → runtime snapshot, sensor injection
- etc.

**Stores must not hold authoritative engine data.** They hold only what the UI needs to render consistently across panels.

---

## UX Principles

- **No account-first flows.** The IDE opens to Welcome or directly to the last project.
- **No SaaS cards as primary layout.** Panels are tool windows, not marketing cards.
- **Keyboard-first.** Menu bar covers all actions; toolbar provides quick access.
- **Problems Panel is the unified diagnostics surface.** All engines feed it.
- **Empty states exist** for every loading surface (spinner → empty → content).
- **Error states are surfaced.** Daemon unavailability shows in status bar and toolbar, not silently.
- **Mock mode** (`VITE_MOCK_DAEMON=true`) enables full UI development without the daemon binary.

---

## Known Limitations (MVP)

- InspectorPanel is a placeholder (future: per-selection property editor).
- Build tab shows no live output.
- Runtime Events tab is not yet wired to the simulation runtime.
- Toolchain health in the status bar is partially mocked (PlatformIO check is hardcoded).
- Physical layout and schematic views use internal mock data (no daemon JSON command yet).
- Editor tabs are not user-reorderable.
- The IDE does not persist open tabs or layout across restarts.

---

## Future Work

- Wire InspectorPanel to selected component properties.
- Add keyboard shortcuts (command palette, Ctrl+Shift+P).
- Add resizable panel splitters.
- Connect Build tab to live `build-firmware` output stream.
- Connect Runtime Events to `runtime-snapshot` polling.
- Implement `validate-all` progress indicator in status bar.
- Persist layout (open tabs, panel sizes) in local storage.
