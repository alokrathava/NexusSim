# Mock Retirement Plan

Track every mock/demo/hardcoded data source and its retirement status.

---

## Production Mock Sources

| Source | File | Purpose | Real Replacement | Status | Blocker |
|---|---|---|---|---|---|
| `MOCK_RECENT` | `stores/project-store.ts` | 4 fake recent projects | `recentProjects: []` — real from store | ✅ **Removed** | — |
| `MOCK_TOOLCHAINS` | `features/welcome/WelcomeScreen.tsx` | Fake toolchain list | `detect_toolchains` Tauri command | ✅ **Removed** (file retired) | — |
| WelcomeScreen as routing | `App.tsx` | Full-screen pre-project launcher | `EmptyIdeState` inside `EditorArea` | ✅ **Removed** | — |
| `openEditorTabs: [...]` init | `stores/ui-store.ts` | 3 tabs pre-opened on load | `[]` — open when project loads | ✅ **Fixed** | — |
| Hardcoded `projectLocation` | `wizardTypes.ts` | `'D:/Projects/NexusSim'` default | `''` — user fills or uses Browse | ✅ **Fixed** | — |
| Hardcoded Open Project path | `WelcomeScreen.tsx` | `'D:/Projects/NexusSim/OpenedProject'` | Tauri `pick_folder` | ✅ **Removed** (file retired) | — |
| `handleToolchainManager` openProject hack | `WelcomeScreen.tsx` | `openProject('__toolchain_manager__', ...)` | Settings dialog toggle | ✅ **Removed** (file retired) | — |
| `buildProjectTree()` static | `features/project/ProjectPanel.tsx` | Hardcoded ESP32 file tree | `read_project_tree` Tauri command | ✅ **Done** (2026-05-21) | — |
| `MOCK_PROJECT_PATH` (HardwareTopology) | `features/hardware-topology/HardwareTopologyEditor.tsx` | Empty string passed to hook | `useProjectStore().activeProjectPath` | ✅ **Fixed** (2026-05-21) | — |
| `MOCK_PROJECT_PATH` (WiringDiagram) | `features/wiring-diagram/WiringDiagramEditor.tsx` | Empty string passed to hook | `useProjectStore().activeProjectPath` | ✅ **Fixed** (2026-05-21) | — |
| `MOCK_PROJECT_PATH` (Schematic) | `features/schematic/SchematicEditor.tsx` | Empty string passed to hook | `useProjectStore().activeProjectPath` | ✅ **Fixed** (2026-05-21) | — |
| `MOCK_PROJECT_PATH` (PowerAnalysis) | `features/power-analysis/PowerAnalysisEditor.tsx` | Empty string passed to hook | `useProjectStore().activeProjectPath` | ✅ **Fixed** (2026-05-21) | — |
| Fake build delay (FirmwareEditor) | `features/firmware/useFirmware.ts` | 1200ms artificial delay | Remove — real daemon latency | ✅ **Fixed** (2026-05-21) | — |
| Panel wiring (PhysicalLayout) | `features/physical-layout/usePhysicalLayout.ts` | Reads real `physical-layout.json` via `read_project_file` | `readProjectFile()` | ✅ **Done** | — |
| Panel wiring (FirmwareEditor) | `features/firmware/useFirmware.ts` | Reads real firmware files from project tree | `readProjectTree()` + `readProjectFile()` | ✅ **Done** | — |
| Panel wiring (RuntimeSimulation) | `features/runtime-simulation/useRuntimeSimulation.ts` | Polls real daemon `runtime-snapshot --json` | `runtimeStart`, `runtimeSnapshot` | ✅ **Done** | — |
| Panel wiring (NetworkTopology) | `features/network-topology/useNetworkTopology.ts` | Reads real daemon `network-topology --json` | `networkTopology` | ✅ **Done** | — |
| Panel wiring (Problems) | `features/problems/useProblems.ts` | Reads real daemon `diagnostics --json` | `diagnostics`, `diagnosticsSummary` | ✅ **Done** | — |
| Panel mock data (ComponentLibrary) | `features/component-library/useComponentLibrary.ts` | Falls back to mock when daemon unavailable | `list-components --json` | ⏳ **Pending** | daemon JSON command |
| Git Panel fully mocked | `features/git/useGit.ts` | Hardcoded fake git changes/log/branches | `MOCK_CHANGES`, `MOCK_LOG`, `MOCK_BRANCHES` | ✅ **Done** (2026-05-21) | — |
| MCP Panel fully mocked | `features/mcp/useMcp.ts` | Hardcoded fake tools and results | `MOCK_TOOLS`, `MOCK_RESULTS` | ⏳ **Pending** | daemon `mcp-list-tools --json` wiring |
| Plugin Manager fully mocked | `features/plugins/usePlugins.ts` | Hardcoded fake plugin list | `MOCK_PLUGINS` | ⏳ **Pending** | daemon `list-plugins --json` wiring |

---

## Test-Only Mocks (Keep)

These mocks are acceptable and should be retained:

| Source | File | Purpose | Keep |
|---|---|---|---|
| `mocks.*` functions | `services/daemon/daemonMocks.ts` | All daemon mock responses | ✅ Keep — behind `VITE_MOCK_DAEMON=true` |
| Test fixtures | `__tests__/fixtures/` | Vitest test data | ✅ Keep |
| Example projects | `examples/` | Real NexusSim projects for tutorials | ✅ Keep — these are real projects |

---

## Retirement Policy

### Phase A (current) — Isolation
- Mocks remain only behind `VITE_MOCK_DAEMON=true` or in test fixtures
- No mock activates in production installed builds
- `isMockMode()` is the single gate in `daemonClient.ts`

### Phase B — Full Retirement (per panel)
For each pending panel:
1. Add `read_project_file` call in the panel hook
2. Parse the JSON and map to panel state
3. Handle empty file (project just created), malformed JSON, and file not found
4. Show "Pending daemon JSON support" when daemon command not yet JSON-native
5. Remove mock data from the hook
6. Add test for panel with real data, empty state, and error state

---

## Rule

> No production UI panel shows fake/demo data without a clear "Pending daemon JSON support" label.

Allowed panel states:
- `no-project` — No project open
- `loading` — Data loading
- `real-data` — Real daemon/file data
- `empty-real` — Real but empty project (newly created)
- `pending-json` — Command not yet JSON-native
- `error` — Typed error state

Not allowed:
- `mock-as-real` — Mock data shown as if it were real project data
