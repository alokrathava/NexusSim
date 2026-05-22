# NexusSim Real IDE Readiness Report

Generated: 2026-05-21

---

## Overall Status: **Partial — Real IDE Foundation**

The app now starts as a real IDE shell. Mock data has been removed from production routing. Core project flows are wired to the C++ daemon. Documentation and Docusaurus site are in place. Panel hydration from real workspace files is the next milestone.

---

## Startup Behavior

| Item | Status |
|---|---|
| App always shows IDE shell | ✅ Fixed — `App.tsx` always renders `IDEShell` |
| Pre-project launcher removed | ✅ Fixed — `WelcomeScreen` removed as routing |
| Empty IDE State inside EditorArea | ✅ Implemented — `EmptyIdeState.tsx` |
| No fake recent projects on startup | ✅ Fixed — `MOCK_RECENT` removed |
| IDE shell panels visible without project | ✅ Working |

---

## New Project

| Item | Status |
|---|---|
| Wizard opens without crash | ✅ Wizard is a modal, error-handled |
| Create failure shows inline error | ✅ `createError` state in wizard |
| Create success sets active project | ✅ `storeOpenProject(path, name)` on success |
| Tauri unavailable handled | ✅ `DAEMON_UNAVAILABLE` result returned |
| Picker cancel handled | ✅ `pickFolder()` returns null → no-op |
| Project location Browse button | ✅ Wired to `pickFolder()` (Tauri only) |
| Default location not hardcoded | ✅ Fixed — empty string default |

---

## Open Project

| Item | Status |
|---|---|
| Open Project uses real folder picker | ✅ `pickFolder()` → `daemonOpenProject()` |
| Open Project success hydrates IDE | ✅ `storeOpenProject()` sets activeProjectPath |
| Open Project failure shows error | ✅ `openError` state in EmptyIdeState |
| Menu bar Open Project wired | ✅ `MenuBar.tsx` calls pick + daemon |

---

## Project Explorer

| Item | Status |
|---|---|
| "No project open" state | ✅ Fixed — guard added to ProjectPanel |
| Static fake tree removed (when no project) | ✅ Guard blocks rendering |
| Real file tree from filesystem | ⏳ **Pending** — `read_project_tree` not yet implemented |
| Static tree shown when project open | ⚠️ Still static (structurally correct, not from filesystem) |

---

## Toolchain Detection

| Item | Status |
|---|---|
| MOCK_TOOLCHAINS removed | ✅ Removed — WelcomeScreen retired |
| Real toolchain detection | ✅ `detect_toolchains` Tauri command implemented |
| Detection shown in EmptyIdeState | ✅ Wired with loading state |
| Detection shown if Tauri unavailable | ✅ Shows "requires desktop app" message |

---

## Panel Hydration

| Panel | Status |
|---|---|
| Project Explorer | ⏳ Static tree pending real filesystem read |
| Problems Panel | ✅ Wired to `diagnostics-summary --json` |
| Runtime Simulation | ✅ Wired to `runtime-snapshot --json` |
| Network Topology | ✅ Wired to `network-topology --json` |
| Hardware Topology | ⏳ Pending `read_project_file` panel wiring |
| Wiring Diagram | ⏳ Pending |
| Schematic Diagram | ⏳ Pending |
| Physical Layout | ⏳ Pending |
| Power Analysis | ⏳ Pending daemon JSON command |
| Component Library | ⏳ Pending daemon JSON command |
| Firmware Editor | ⏳ Pending |

---

## Mock/Demo Removal

| Mock | Status |
|---|---|
| `MOCK_RECENT` | ✅ Removed |
| `MOCK_TOOLCHAINS` | ✅ Removed (WelcomeScreen retired) |
| WelcomeScreen as routing | ✅ Removed |
| `openEditorTabs` pre-opened | ✅ Fixed to `[]` |
| `buildProjectTree()` static | ⚠️ Still present when project open |
| `daemonMocks.ts` | ✅ Isolated behind `VITE_MOCK_DAEMON=true` |
| Panel mock data | ⏳ Panel-by-panel retirement pending |

---

## Code Mental Map

| Item | Status |
|---|---|
| `docs/architecture/code-mental-map.md` | ✅ Created with Mermaid diagrams |
| Docusaurus docs site | ✅ Scaffolded at `docs-site/` |
| 13 required doc pages | ✅ All created |
| Architecture describes real behavior | ✅ Verified |
| Docs describe no fake behavior as real | ✅ Verified |

---

## Critical Blockers for Next Milestone

1. **Real project file tree** — `read_project_tree` Tauri command needed. ProjectPanel renders static structure.
2. **Panel hydration from workspace files** — Hardware Topology, Physical Layout, Schematic, Firmware editors still render mock/scaffolded data when project open.
3. **Component Library JSON** — `list-components` daemon command needs `--json` flag support.
4. **Power Analysis JSON** — `analyze-power` daemon command needs `--json` flag support.
5. **Cross-platform folder picker** — Current `pick_folder` is Windows-only via PowerShell. macOS/Linux needs `tauri-plugin-dialog`.

---

## Commands Run

```powershell
npm run -w apps/desktop typecheck  # ✅ passes clean
```

Daemon tests: 18/18 passing (from prior session, not re-run in this session).
