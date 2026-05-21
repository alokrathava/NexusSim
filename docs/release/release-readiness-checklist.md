# NexusSim Release Readiness Checklist

**Version:** 0.1.0-alpha  
**Last updated:** 2026-05-21

Use this checklist before any internal or external alpha release. Each item must
be either checked or explicitly acknowledged as a known limitation.

---

## Product Readiness

- [ ] Project launcher (Welcome Screen) works
- [x] New Project Wizard UI works (mock mode)
- [ ] New Project Wizard calls daemon and creates real project on disk
- [x] IDE shell loads when project is active
- [x] Project Explorer renders file tree (mock mode)
- [ ] Project Explorer reflects real workspace files from daemon
- [x] Component Library panel works (mock mode)
- [ ] Component Library loads from daemon (`list-components --json`)
- [x] Problems Panel renders diagnostics (mock mode)
- [ ] Problems Panel populated from live `diagnostics-summary --json`
- [x] Runtime simulation panel works (mock mode)
- [ ] Runtime simulation panel connects to live daemon snapshot
- [x] Network topology panel works (mock mode)
- [ ] Network topology panel connects to live daemon
- [x] Errors are visible to users
- [x] Daemon unavailable state is handled (shows "unavailable" in StatusBar)
- [x] Toolchain Manager panel exists
- [ ] Toolchain Manager detects real toolchains

---

## Daemon Readiness

- [x] C++ daemon builds from clean checkout (Linux, Windows/MSYS2)
- [ ] C++ daemon builds from clean checkout (macOS)
- [x] Core tests pass — 18/18 (Linux, Windows/MSYS2)
- [ ] Core tests pass (macOS)
- [x] E2E/integration tests pass (E2E_EngineStackTests)
- [x] Daemon supports `--health`, `--engines`, `--version` JSON commands
- [x] Daemon supports `create-project --json`
- [x] Daemon supports `open-project --json`
- [x] Daemon supports `validate-project --json`
- [x] Daemon supports `validate-electrical --json`
- [x] Daemon supports `validate-all --json`
- [x] Daemon supports `diagnostics-summary --json`
- [x] Daemon supports `runtime-snapshot --json`
- [x] Daemon supports `network-topology --json`
- [ ] Daemon supports `list-components --json` (currently experimental/text)
- [ ] Daemon supports `analyze-power --json` (currently experimental/text)
- [ ] Daemon supports `runtime-start --json` (currently experimental/text)
- [x] Daemon returns structured errors with `code`, `message` fields
- [x] Daemon does not depend on local absolute paths
- [x] Daemon binary name is `nexussim_daemon` (Linux/macOS) / `nexussim_daemon.exe` (Windows)

---

## UI / Adapter Readiness

- [ ] Tauri app scaffolded (`Cargo.toml`, `tauri.conf.json`, `main.rs`)
- [ ] Tauri app builds successfully
- [x] Daemon adapter layer exists (`apps/desktop/src/services/daemon/`)
- [x] All daemon calls go through typed adapter functions in `daemonCommands.ts`
- [x] No UI component calls `invokeDaemon` directly
- [x] No UI component calls `window.__TAURI__` directly
- [x] UI does not write `nexus.project.json` or workspace files from TypeScript
- [x] Mock mode works correctly (`VITE_MOCK_DAEMON=true`)
- [x] Mock mode clearly falls back when Tauri is unavailable
- [x] `isMockMode()` guard pattern used in all adapter functions
- [ ] Frontend test suite has at least 10 passing tests
- [x] TypeScript `tsc --noEmit` passes with zero errors
- [x] Frontend `vite build` produces a clean bundle

---

## Packaging Readiness

- [ ] Tauri app builds on Windows
- [ ] Tauri app builds on macOS
- [ ] Tauri app builds on Linux
- [ ] Windows installer (`.msi` or `.exe`) generated
- [ ] macOS `.dmg` or `.app.zip` generated
- [ ] Linux `.AppImage` or `.deb` generated
- [ ] Daemon binary bundled as Tauri sidecar or external binary
- [ ] Required runtime DLLs bundled on Windows (or static build configured)
- [x] Daemon binary uploadable as GitHub Actions artifact (daemon-only)
- [x] Frontend dist uploadable as GitHub Actions artifact (web preview)
- [ ] Artifacts include install/run instructions

---

## Alpha Release Readiness

- [x] `docs/release/alpha-build-notes.md` exists
- [x] `docs/release/project-readiness-report.md` exists
- [x] Install/run instructions exist (web preview)
- [ ] Install/run instructions exist for native app
- [x] Known limitations documented
- [x] No secrets required to build
- [x] No paid/private SDK required
- [x] No external hardware required to launch app
- [ ] Feedback channel documented
- [ ] Example project available in `examples/` for alpha testers

---

## CI / Automation Readiness

- [x] Daemon CI runs on Linux (GitHub Actions)
- [x] Daemon CI runs on Windows (GitHub Actions, MSYS2)
- [ ] Daemon CI runs on macOS (GitHub Actions)
- [x] TypeScript CI runs on Linux (GitHub Actions)
- [x] Release build workflow exists (`.github/workflows/release-build.yml`)
- [x] Release workflow triggered manually via `workflow_dispatch`
- [x] Release workflow triggered on `v*` tags
- [x] Artifacts uploaded from release workflow
- [x] No secrets required for CI
- [ ] E2E Playwright tests run in CI

---

## Security Checklist

- [x] Daemon only binds to `127.0.0.1`
- [x] Daemon command allowlist enforced in `commands.rs`
- [x] Args passed as discrete arrays (no shell string concatenation)
- [x] No secrets in source code
- [x] `build-firmware` requires explicit user confirmation before call
- [x] MCP tool inputs pre-serialized, never built by string interpolation
- [x] No hardcoded developer machine paths

---

## Status Summary

```text
Blocker items:           5
High priority gaps:      4
Medium priority gaps:    3
Low priority gaps:       2
Fully checked items:    ~30
```

**Overall assessment:** Not ready for native binary alpha.  
Ready for mock-mode web preview alpha.

See `docs/release/project-readiness-report.md` for full details.
