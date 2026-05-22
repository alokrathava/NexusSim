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
| `buildProjectTree()` static | `features/project/ProjectPanel.tsx` | Hardcoded ESP32 file tree | `read_project_tree` Tauri command | ⏳ **Pending** | `read_project_tree` not implemented |
| Panel mock data (HardwareTopology) | `features/hardware-topology/useHardwareTopology.ts` | Mock topology nodes | `read_project_file('hardware/topology.json')` | ⏳ **Pending** | Panel wiring task |
| Panel mock data (WiringDiagram) | `features/wiring-diagram/useWiringDiagram.ts` | Mock wiring | `read_project_file('hardware/schematic.json')` | ⏳ **Pending** | Panel wiring task |
| Panel mock data (Schematic) | `features/schematic/useSchematic.ts` | Mock schematic | `read_project_file('hardware/schematic.json')` | ⏳ **Pending** | Panel wiring task |
| Panel mock data (PhysicalLayout) | `features/physical-layout/usePhysicalLayout.ts` | Mock layout | `read_project_file('physical/physical-layout.json')` | ⏳ **Pending** | Panel wiring task |
| Panel mock data (PowerAnalysis) | `features/power-analysis/usePowerAnalysis.ts` | Mock power | `analyze-power --json` | ⏳ **Pending** | Daemon JSON command |
| Panel mock data (ComponentLibrary) | `features/component-library/useComponentLibrary.ts` | 25-component mock | `list-components --json` | ⏳ **Pending** | Daemon JSON command |
| Panel mock data (FirmwareEditor) | `features/firmware/useFirmware.ts` | Mock firmware state | `detect-firmware --json` (or `read_project_file`) | ⏳ **Pending** | Panel wiring task |
| Panel mock data (RuntimeSimulation) | `features/runtime-simulation/useRuntimeSimulation.ts` | Mock runtime state | `runtime-snapshot --json` (✅ JSON-native) | ⏳ **Pending** wiring | Connect to real endpoint |
| Panel mock data (NetworkTopology) | `features/network-topology/useNetworkTopology.ts` | Mock network | `network-topology --json` (✅ JSON-native) | ⏳ **Pending** wiring | Connect to real endpoint |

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
