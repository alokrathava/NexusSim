# NexusSim Live Validation Plan

This document describes the debounced validation pipeline that keeps the
Problems Panel and status bar up to date as the user edits a project.

---

## Principles

1. **Do not spam daemon calls.** Canvas interactions and editor edits fire many rapid events. All daemon validation calls must pass through a debounce gate.
2. **The Problems Panel is the unified output.** Every engine feeds the Problems Panel. No engine shows inline errors in a separate notification system.
3. **Canvas markers are additive.** Editor canvases (Hardware Topology, Physical Layout) may show inline severity markers derived from the last validation result, but they do not run independent validation.
4. **Validation is read-only.** Validation never mutates the project. Only user-confirmed actions change project state.
5. **Mock mode uses the adapter.** Validation hooks work identically in mock mode — they just receive mock diagnostics from `daemonMocks.ts`.

---

## Hook Hierarchy

```
IDEShell (mount point)
├── useDaemonStatus()          — health check on mount → daemonStatus in store
└── useLiveValidation(path)    — debounced summary on path change → diagnosticCounts in store

EditorArea / Feature Hooks
├── useHardwareTopology(path)  — list-electrical-components + list-nets + validate-electrical
├── useWiringDiagram(path)     — list-nets + validate-electrical
├── usePhysicalLayout(path)    — internal mock (future: physical-layout JSON)
├── usePowerAnalysis(path)     — analyze-power + power-report
├── useFirmware(path)          — detect-firmware + firmware-targets
├── useRuntimeSimulation(path) — runtime-start + runtime-snapshot
├── useNetworkTopology(path)   — network-topology + validate-network
└── useProblems()              — diagnostics + diagnostics-summary (Problems Panel)
```

---

## useLiveValidation (Shell Level)

**File:** `hooks/useLiveValidation.ts`

**Trigger:** Project path changes (debounced by 800ms).

**Daemon call:** `diagnostics-summary` — returns aggregate counts only, not the full list.

**Store update:** `setDiagnosticCounts({ total, fatal, errors, warnings, infos, hints, hasBlockers })`.

**Consumers:** Status bar (error/warning counts), Activity bar (Problems badge).

**Race protection:** Sequence counter (`seqRef`) ensures stale results from cancelled calls are never written to the store.

```
projectPath changes
  → useDebounce(path, 800ms)
    → debouncedPath changes
      → run(debouncedPath)
        → diagnosticsSummary(path)
          → if still current seq: setDiagnosticCounts(...)
```

---

## useIDEActions (Toolbar Level)

**File:** `hooks/useIDEActions.ts`

**Trigger:** User clicks "Validate All" in the toolbar or menu.

**Daemon call:** `validate-all` — runs all engines, persists `diagnostics.json`, returns summary.

**Store update:** `setDiagnosticCounts(...)` + opens Problems tab.

**UI feedback:** Toolbar button shows a spinner while in-flight; disabled when no project is open or daemon is unavailable.

---

## Domain Validation Debounce Table

| Domain | Hook | Debounce | Trigger | Daemon call |
|---|---|---|---|---|
| Summary (status bar) | `useLiveValidation` | 800ms on path change | Project open | `diagnostics-summary` |
| Full problems list | `useProblems` | Manual reload | User action | `diagnostics` |
| Electrical | `useHardwareTopology` | On mount | Project open | `validate-electrical` |
| Electrical (wiring) | `useWiringDiagram` | On mount | Project open | `validate-electrical` |
| Power | `usePowerAnalysis` | On mount | Project open | `analyze-power`, `power-report` |
| Physical | `usePhysicalLayout` | On mount | Project open | (mock; future: `validate-physical`) |
| Network | `useNetworkTopology` | On mount | Project open | `validate-network` |
| Firmware | `useFirmware` | On mount | Project open | `detect-firmware`, `firmware-targets` |

---

## Problems Panel Data Flow

```
C++ daemon (DiagnosticsEngine)
  → diagnostics-summary [--json] → DiagnosticsSummaryData
  → diagnostics → DiagnosticsListData

TypeScript adapter
  → diagnosticsSummary(path) → DaemonResult<DiagnosticsSummaryData>
  → diagnostics(path)        → DaemonResult<DiagnosticsListData>

useProblems hook
  → sorted by severity
  → filtered by ProblemFilter + search query
  → visibleProblems[]

ProblemsPanel
  → FilterBar (counts per severity)
  → ProblemRow per problem (message, reason, suggestedFix, affectedItems)
  → summary footer (total, hasBlockers)
```

---

## Canvas Validation Markers

Feature editors receive diagnostic data from their own hooks and render inline markers:

| Editor | Marker type | Source |
|---|---|---|
| Hardware Topology | Node border color (ok/warning/error) | `validate-electrical` diagnostics |
| Wiring Diagram | Row warning icons | `validate-electrical` diagnostics |
| Physical Layout | Heatmap overlay, marker icons | Internal mock (future: engine) |
| Schematic | Component outline color | Mock |
| Power Analysis | Rail gauge fill, overcurrent badge | `power-report` |

---

## Future: Incremental Validation

When the daemon supports incremental validation (e.g., `validate-electrical --component <id>`), the debounce targets will shrink from project-level to component-level. The hooks are already structured to accept a `projectPath` parameter, making this migration additive rather than breaking.

---

## Future: WebSocket Telemetry

`/ws/telemetry` will push runtime events and incremental diagnostic updates from the daemon to the UI. When implemented:
- `useLiveValidation` will subscribe to telemetry instead of polling.
- Runtime Events tab will show live event stream.
- Status bar runtime indicator will update in real time.
