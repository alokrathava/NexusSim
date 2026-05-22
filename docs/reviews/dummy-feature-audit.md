# NexusSim Dummy Feature Audit

**Date:** 2026-05-21  
**Auditor:** Claude Code  
**Status:** In Progress — P0/P1 fixed, P2/P3 pending

---

## Summary

Audit of all dummy, mock, hardcoded, scaffolded, and placeholder UI features in
`apps/desktop/`. Features are classified by priority and fix status.

---

## Feature Audit Table

| Feature | File(s) | Current Behavior | Mock Source | Real Data Source | Priority | Status |
|---------|---------|-----------------|------------|-----------------|----------|--------|
| **Hardware Topology Editor** | `features/hardware-topology/HardwareTopologyEditor.tsx` | Was passing `MOCK_PROJECT_PATH=''` to hook | `const MOCK_PROJECT_PATH = ''` | `useProjectStore().activeProjectPath` → daemon `network-topology` | P0 | ✅ Fixed |
| **Schematic Editor** | `features/schematic/SchematicEditor.tsx` | Was passing `MOCK_PROJECT_PATH=''` to hook | `const MOCK_PROJECT_PATH = ''` | `useProjectStore().activeProjectPath` → daemon `list-nets` | P0 | ✅ Fixed |
| **Wiring Diagram Editor** | `features/wiring-diagram/WiringDiagramEditor.tsx` | Was passing `MOCK_PROJECT_PATH=''` to hook | `const MOCK_PROJECT_PATH = ''` | `useProjectStore().activeProjectPath` → daemon `list-nets` | P0 | ✅ Fixed |
| **Power Analysis Editor** | `features/power-analysis/PowerAnalysisEditor.tsx` | Was passing `MOCK_PROJECT_PATH=''` to hook | `const MOCK_PROJECT_PATH = ''` | `useProjectStore().activeProjectPath` → daemon `analyze-power` | P0 | ✅ Fixed |
| **Firmware build fake delay** | `features/firmware/useFirmware.ts` | 1200ms artificial `setTimeout` before real daemon call | `await new Promise<void>((r) => setTimeout(r, 1200))` | Remove — daemon timing is real | P1 | ✅ Fixed |
| **Project Explorer** | `features/project/ProjectPanel.tsx` | Reads real filesystem tree via `read_project_tree` Tauri command | None — already real | `readProjectTree(activeProjectPath)` | P0 | ✅ Already real |
| **Network Topology** | `features/network-topology/NetworkTopologyEditor.tsx` | Reads real daemon `network-topology --json` | None — already real | daemon `network-topology` | P1 | ✅ Already real |
| **Network Topology Panel** | `features/network-topology/NetworkTopologyPanel.tsx` | Reads real daemon | None — already real | daemon | P1 | ✅ Already real |
| **Physical Layout** | `features/physical-layout/PhysicalLayoutEditor.tsx` | Reads real `physical/physical-layout.json` via `read_project_file` | None — already real | `readProjectFile()` | P1 | ✅ Already real |
| **Firmware Editor** | `features/firmware/FirmwareEditor.tsx` | Reads real firmware files from project tree | None — already real | `readProjectTree()` + `readProjectFile()` | P1 | ✅ Already real |
| **Problems Panel** | `features/problems/ProblemsPanel.tsx` | Reads real daemon `diagnostics --json` | None — already real | daemon `diagnostics` + `diagnostics-summary` | P0 | ✅ Already real |
| **Runtime Simulation** | `features/runtime-simulation/RuntimeSimulationEditor.tsx` | Polls real daemon `runtime-snapshot --json` | None — already real | daemon `runtime-start`, `runtime-snapshot` | P1 | ✅ Already real |
| **Daemon mock layer** | `services/daemon/daemonMocks.ts` | Complete mock responses for all daemon commands | `VITE_MOCK_DAEMON=true` env var | Real daemon via Tauri IPC | P2 | ✅ Quarantined (env-gate only) |
| **Git Panel** | `features/git/useGit.ts` | Hardcoded fake git changes/log/branches; fake async delays | `MOCK_CHANGES`, `MOCK_LOG`, `MOCK_BRANCHES` | Real `git` CLI via Tauri command | P2 | Pending |
| **MCP Panel** | `features/mcp/useMcp.ts` | Hardcoded fake MCP tools and resources; fake call latency | `MOCK_TOOLS`, `MOCK_RESOURCES`, `MOCK_RESULTS` | Real daemon `mcp-list-tools --json`, `mcp-call --json` | P2 | Pending |
| **Plugin Manager** | `features/plugins/usePlugins.ts` | Hardcoded fake plugin list | `MOCK_PLUGINS` | Real daemon `list-plugins --json`, `discover-plugins --json` | P2 | Pending |
| **Component Library** | `features/component-library/useComponentLibrary.ts` | Uses daemon `list-components --json` with mock fallback | `daemonMocks.mockListComponents()` | daemon `list-components --json` | P2 | Partially real (daemon-gated) |
| **Welcome Screen — Import** | `features/welcome/WelcomeScreen.tsx:288` | Empty callback (no-op) | `// TODO wire Tauri dialog.open()` | `tauri-plugin-dialog` to pick `.nxs` archive | P3 | Pending |
| **Welcome Screen — Clone GitHub** | `features/welcome/WelcomeScreen.tsx:292` | Empty callback (no-op) | `// TODO Task N` | Git clone via Tauri shell command | P3 | Pending |
| **Welcome Screen — Toolchain Mgr** | `features/welcome/WelcomeScreen.tsx:296` | Empty callback (no-op) | `// TODO navigate` | Open toolchain panel in IDEShell | P3 | Pending |
| **Welcome Screen — Settings** | `features/welcome/WelcomeScreen.tsx:300` | Empty callback (no-op) | `// TODO navigate` | Open settings dialog in IDEShell | P3 | Pending |
| **Schematic — NC placeholder pin** | `features/schematic/useSchematic.ts:163` | Adds NC pin when component has no defined pins | Fallback placeholder | Real pin data from component registry | P3 | Pending |

---

## Mock Architecture

### Daemon Mock Layer (correctly quarantined)

`apps/desktop/src/services/daemon/daemonMocks.ts` contains complete mock responses
for every daemon command. These are activated only via:

```
VITE_MOCK_DAEMON=true
```

Set in `.env.development` for browser-only development. **Never set in production
builds.** This is architecturally correct.

### Production Mock Policy

Allowed mock surfaces:

```
apps/desktop/src/__tests__/fixtures/      test fixtures only
VITE_MOCK_DAEMON=true                     development mock mode (browser-only dev)
```

Not allowed in production:

```
const MOCK_PROJECT_PATH = ''              (fixed — all 4 editors now use project store)
hardcoded fake data without env gate      (git/mcp/plugins: P2 to fix)
fake async delays simulating real work    (build delay fixed)
```

---

## P0 Fixes Applied (2026-05-21)

### 1. HardwareTopologyEditor — Real project path wired
**Before:** `const MOCK_PROJECT_PATH = ''; useHardwareTopology(MOCK_PROJECT_PATH)`  
**After:** `const activeProjectPath = useProjectStore((s) => s.activeProjectPath); useHardwareTopology(activeProjectPath)`

### 2. SchematicEditor — Real project path wired
**Before:** `const MOCK_PROJECT_PATH = ''; useSchematic(MOCK_PROJECT_PATH)`  
**After:** `const activeProjectPath = useProjectStore((s) => s.activeProjectPath); useSchematic(activeProjectPath)`

### 3. WiringDiagramEditor — Real project path wired
**Before:** `const MOCK_PROJECT_PATH = ''; useWiringDiagram(MOCK_PROJECT_PATH)`  
**After:** `const activeProjectPath = useProjectStore((s) => s.activeProjectPath); useWiringDiagram(activeProjectPath)`

### 4. PowerAnalysisEditor — Real project path wired
**Before:** `const MOCK_PROJECT_PATH = ''; usePowerAnalysis(MOCK_PROJECT_PATH)`  
**After:** `const activeProjectPath = useProjectStore((s) => s.activeProjectPath); usePowerAnalysis(activeProjectPath)`

### 5. Firmware build — Fake delay removed
**Before:** `await new Promise<void>((r) => setTimeout(r, 1200))` before daemon call  
**After:** Direct daemon call — real build latency from `build-firmware --json`

---

## Remaining Work

### P2 — Git, MCP, Plugin Panels

These panels are currently fully mocked. They require new daemon JSON commands or
native git integration before real data can be shown. Until then they display
plausible but fake data.

**Acceptable interim state:** Add an info banner to each panel:

```
"[Dev mode] Showing placeholder data — real git/MCP/plugin integration pending."
```

This prevents confusion in production if these panels are ever shipped.

**Required daemon commands (to be added later):**

| Feature | Command |
|---------|---------|
| Git status | Native `git status` via Tauri shell (not daemon) |
| Git log | Native `git log --oneline` via Tauri shell |
| Git commit | Native `git commit` via Tauri shell (gated: user approval) |
| MCP tools | daemon `mcp-list-tools --json` (exists) |
| MCP call | daemon `mcp-call --json` (exists, mock result only) |
| Plugin list | daemon `list-plugins --json` (exists) |
| Plugin discover | daemon `discover-plugins --json` (exists) |

### P3 — Welcome Screen, Schematic NC pin

Low priority — Welcome Screen is shown only when no project is open. The import,
clone, and navigate callbacks can be wired once the corresponding panels/commands
are built.

---

## Definition of Done (this audit)

- [x] Audit document created
- [x] P0: 4 editors wired to real project path
- [x] P1: Fake firmware build delay removed
- [ ] P2: Git/MCP/Plugin panels show honest pending state
- [ ] P3: Welcome Screen callbacks wired
- [ ] Tests for panel states (empty / error / real data)
- [ ] typecheck passes clean
