# NexusSim Project Readiness Report

**Date:** 2026-05-21  
**Version:** 0.1.0-alpha  
**Assessed by:** Claude Code review

---

## Overall Status

> **Not ready for internal alpha as a native desktop binary.**
> Ready for internal alpha as a mock-mode web preview.

The C++ daemon engine is production-quality and fully tested. The frontend architecture
and adapter layer are sound. The blocking gap is that **Tauri is not yet scaffolded**:
`apps/desktop/src-tauri/` contains only a forward-reference `commands.rs`; there is
no `Cargo.toml`, `tauri.conf.json`, or `main.rs`. The app cannot be packaged as a
native executable until Tauri is scaffolded.

Until then:
- Daemon can be distributed as a standalone CLI binary.
- Frontend can be run as a web app (`npm run dev` / `npm run build` + static serve).
- All UI panels work fully with mock data (`VITE_MOCK_DAEMON=true`).

---

## Build Status

| Component | Status | Notes |
|-----------|--------|-------|
| Daemon build (Windows/MSYS2) | **Pass** | 18/18 tests pass inside MSYS2 shell or PowerShell with UCRT64 in PATH |
| Daemon build (Linux) | **Pass** | Confirmed by CI |
| Daemon build (macOS) | **Untested** | No macOS CI job exists; code is portable C++20, expected to work |
| Frontend `tsc` typecheck | **Pass** | Zero errors |
| Frontend `vite build` | **Pass** | 435 KB JS bundle, clean |
| Frontend tests | **Fail** | No test files exist; `vitest run` exits 1 |
| Tauri app build | **Blocked** | Tauri not scaffolded |
| Windows native installer | **Blocked** | Tauri not scaffolded |
| macOS DMG | **Blocked** | Tauri not scaffolded |
| Linux AppImage | **Blocked** | Tauri not scaffolded |

---

## Product Flow Status

| Flow | Status | Notes |
|------|--------|-------|
| Welcome screen | **Pass** | Displays when no project open |
| New Project Wizard | **Partial** | UI complete; calls `createProject` adapter which is JSON-native, but requires Tauri to reach the daemon |
| Open Project | **Partial** | UI + adapter ready; blocked by Tauri |
| Project Explorer | **Mock** | Shows file tree from mock data |
| Component Library | **Mock** | 25 components from mock; `list-components` daemon command is experimental (text output) |
| Hardware Topology Editor | **Mock** | SVG canvas renders mock topology; no mutation commands yet |
| Wiring Diagram Editor | **Mock** | Net-grouped table from mock data |
| Schematic Editor | **Mock** | IC symbol rendering from mock data |
| Power Analysis Editor | **Mock** | Rail gauges + runtime analysis from mock data |
| Physical Layout Editor | **Mock** | 6-layer canvas, FOV cones, CoG from mock data |
| Firmware Editor | **Mock** | Monaco editor stub; `detect-firmware` experimental |
| Runtime Simulation | **Partial** | `runtime-snapshot` JSON-native; hook and editor wired; blocked by Tauri |
| Network Topology Editor | **Partial** | `network-topology` JSON-native; hook wired; blocked by Tauri |
| Problems Panel | **Partial** | `diagnostics-summary` JSON-native; hook wired; blocked by Tauri |
| Toolchain Manager | **Mock** | Status display from mock data |
| Plugin Manager | **Mock** | `list-plugins` experimental |
| MCP / AI Panel | **Mock** | `mcp-list-tools` experimental |
| Import / Export | **Mock** | Both daemon commands experimental |
| Git Panel | **Mock** | UI-only placeholder |

---

## Release Blockers

### Blocker — Tauri Not Scaffolded

`apps/desktop/src-tauri/` contains `commands.rs` only, as a forward reference.
There is no `Cargo.toml`, `tauri.conf.json`, `src-tauri/main.rs`, or
`src-tauri/build.rs`. The desktop app cannot be compiled as a native binary.

**Resolution:** Scaffold Tauri (v2 recommended), wire `commands.rs` into `main.rs`,
add `tauri.conf.json`, add `Cargo.toml` with `tauri` dependency.

**Estimated effort:** 1–2 days of scaffolding + testing.

### Blocker — No Frontend Tests

`vitest run` finds zero test files and exits with code 1. This means CI reports
a test failure for the frontend. No adapter, hook, or store logic is tested.

**Resolution:** Add at minimum: adapter mock-mode tests, store transition tests,
and a vitest setup that runs without Tauri.

### High — Windows Daemon Binary Needs DLLs When Distributed Standalone

Daemon is built with MinGW/UCRT64. Outside the MSYS2 shell, the binary requires:
- `libgcc_s_seh-1.dll`
- `libstdc++-6.dll`
- `libwinpthread-1.dll`

When launched from Tauri, these DLLs must be bundled alongside the daemon binary.

**Resolution:** Either (a) build with `-static-libgcc -static-libstdc++` for release,
or (b) bundle the three DLLs as Tauri sidecar resources.

### High — macOS Daemon Build Never Tested

No macOS matrix entry in any existing CI workflow. The C++ code uses standard
library only with bundled nlohmann/json, so it should compile, but it is unverified.

**Resolution:** Add `macos-latest` matrix entry to daemon CI.

### High — Redundant CI Workflows

Three overlapping CI workflows exist:
- `ci.yml` — TypeScript only
- `daemon-ci.yml` — Daemon build/test + health check + static analysis
- `cmake-multi-platform.yml` — Duplicate daemon CI, fewer features

**Resolution:** Consolidate or mark `cmake-multi-platform.yml` as deprecated.

### Medium — Daemon Binary Path Discovery Is Dev-Only

`commands.rs` uses relative path heuristics (`../../daemon/build/Debug/...`) for
development. Production packaging requires Tauri's sidecar bundling mechanism.

**Resolution:** Implement proper Tauri sidecar registration in `tauri.conf.json`
once Tauri is scaffolded.

### Medium — No Hardware Graph Mutation Commands

The UI can display topology (from mock) but there are no daemon commands for
`add-component`, `add-wire`, `remove-component` etc. Hardware graph mutations
from the UI are not yet possible.

### Low — No App Icons / Window Title / Installer Metadata

These are standard Tauri config items needed before any installer is credible.

### Low — No `.env.example` File

The `VITE_MOCK_DAEMON=true` environment variable is essential for development
but undocumented in a `.env.example`. New contributors must discover it from source.

---

## Daemon Command Matrix

| Command | JSON Status | Adapter Status | Used By | Gap |
|---------|-------------|----------------|---------|-----|
| `--health` | Stable JSON | `daemonHealth()` | StatusBar, useDaemonStatus | None |
| `--engines` | Stable JSON | `daemonEngines()` | StatusBar, useDaemonStatus | None |
| `create-project` | Stable JSON | `createProject()` | New Project Wizard | Tauri required |
| `open-project` | Stable JSON | `openProject()` | Welcome Screen | Tauri required |
| `validate-project` | Stable JSON | `validateProject()` | IDE actions | Tauri required |
| `validate-electrical` | Stable JSON | `validateElectrical()` | Wiring + Problems | Tauri required |
| `validate-all` | Stable JSON | `validateAll()` | IDE toolbar | Tauri required |
| `diagnostics-summary` | Stable JSON | `diagnosticsSummary()` | useLiveValidation | Tauri required |
| `runtime-snapshot` | Stable JSON | `runtimeSnapshot()` | Runtime panel | Tauri required |
| `network-topology` | Stable JSON | `networkTopology()` | Network panel | Tauri required |
| `list-components` | Experimental | `listComponents()` | Component Library | JSON support needed |
| `search-components` | Experimental | `searchComponents()` | Component Library | JSON support needed |
| `show-component` | Experimental | `showComponent()` | Component detail | JSON support needed |
| `validate-components` | Experimental | `validateComponents()` | Problems panel | JSON support needed |
| `list-electrical-components` | Experimental | `listElectricalComponents()` | Schematic | JSON support needed |
| `list-nets` | Experimental | `listNets()` | Wiring | JSON support needed |
| `analyze-power` | Experimental | `analyzePower()` | Power panel | JSON support needed |
| `validate-power` | Experimental | `validatePower()` | Power panel | JSON support needed |
| `power-report` | Experimental | `powerReport()` | Power panel | JSON support needed |
| `diagnostics` | Experimental | `diagnostics()` | Problems panel | JSON support needed |
| `clear-diagnostics` | Experimental | `clearDiagnostics()` | IDE toolbar | JSON support needed |
| `detect-firmware` | Experimental | `detectFirmware()` | Firmware editor | JSON support needed |
| `firmware-targets` | Experimental | `firmwareTargets()` | Firmware editor | JSON support needed |
| `build-firmware` | Experimental | `buildFirmware()` | Firmware editor | JSON support needed |
| `runtime-start` | Experimental | `runtimeStart()` | Runtime panel | JSON support needed |
| `runtime-tick` | Experimental | `runtimeTick()` | Runtime panel | JSON support needed |
| `validate-network` | Experimental | `validateNetwork()` | Network panel | JSON support needed |
| `network-path` | Experimental | `networkPath()` | Network panel | JSON support needed |
| `list-plugins` | Experimental | `listPlugins()` | Plugin manager | JSON support needed |
| `discover-plugins` | Experimental | `discoverPlugins()` | Plugin manager | JSON support needed |
| `validate-plugins` | Experimental | `validatePlugins()` | Plugin manager | JSON support needed |
| `mcp-list-tools` | Experimental | `mcpListTools()` | MCP panel | JSON support needed |
| `mcp-list-resources` | Experimental | `mcpListResources()` | MCP panel | JSON support needed |
| `mcp-call` | Experimental | `mcpCall()` | MCP panel | JSON support needed |
| `mcp-read-resource` | Experimental | `mcpReadResource()` | MCP panel | JSON support needed |
| `export-project` | Experimental | `exportProject()` | Import/Export | JSON support needed |
| `import-project` | Experimental | `importProject()` | Import/Export | JSON support needed |
| `export-diagnostics` | Experimental | `exportDiagnostics()` | Import/Export | JSON support needed |

**Stable JSON-native:** 10 of 38 commands (26%)

---

## Alpha Instructions (Once Tauri Is Scaffolded)

### Download Artifact from GitHub Actions

1. Open the NexusSim repository on GitHub.
2. Click **Actions** → **Release Build** workflow.
3. Click the most recent successful run.
4. Under **Artifacts**, download the artifact for your platform:
   - `NexusSim-alpha-windows-x64`
   - `NexusSim-alpha-macos-universal`
   - `NexusSim-alpha-linux-x64`

### Running the Daemon CLI (Available Now)

The daemon binary is available as a GitHub Actions artifact today:

```bash
# Windows — download and run from MSYS2 terminal or with UCRT64 DLLs in PATH
./nexussim_daemon.exe --health

# Linux
./nexussim_daemon --health

# macOS (once tested)
./nexussim_daemon --health
```

### Running the Web Preview (Available Now)

```bash
git clone <repo>
npm install
VITE_MOCK_DAEMON=true npm run dev
# Open http://localhost:1420
```

---

## Known Limitations

1. All UI panels use mock data when Tauri is unavailable.
2. Hardware graph mutations (add/remove component, add wire) not yet implemented as daemon commands.
3. No syntax checking in Firmware Editor until clangd/pyright integration.
4. No SPICE-level electrical simulation — rule-based validation only.
5. Windows daemon binary requires MSYS2 UCRT64 DLLs unless built with static linking.
6. macOS build untested.
7. No authentication or session management for daemon (local-only, by design).
8. Plugin and MCP systems work in daemon CLI but are not JSON-native yet.

---

## Recommended Next Prompts

1. **Scaffold Tauri** — Add `Cargo.toml`, `tauri.conf.json`, `main.rs`, and `build.rs` to `apps/desktop/src-tauri/`. Wire `commands.rs` into the Tauri builder. This is the single highest-value unblocking action.

2. **Add frontend tests** — Add vitest test files for `daemonCommands.ts` (mock mode), `project-store.ts`, `ui-store.ts`, and `useRuntimeSimulation.ts`. Minimum 10 tests to unblock CI.

3. **Promote remaining JSON commands** — Expand `--json` support to `list-components`, `analyze-power`, `runtime-start`, `runtime-tick` — the four highest-priority experimental commands needed for the core demo workflow.

4. **Add hardware graph mutation commands** — Implement `add-component`, `remove-component`, `add-connection`, `remove-connection` in daemon with JSON output so the Hardware Topology Editor can perform real mutations.

5. **Add macOS to daemon CI** — Add `macos-latest` matrix entry to `daemon-ci.yml` and verify the C++20 build with Apple Clang.
