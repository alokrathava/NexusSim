# NexusSim Production Readiness Checklist

Last updated: 2026-05-18

---

## Build

- [x] Daemon builds from clean checkout on Windows (MSYS2 UCRT64 GCC)
- [x] Daemon builds from clean checkout on Ubuntu (GCC)
- [x] C++20 standard enforced
- [x] No hardcoded absolute paths in source
- [x] Build uses CMake + Ninja (no MSVC-only or Make-only assumptions)
- [x] nlohmann/json bundled as fallback when not found via `find_package`
- [ ] macOS Clang build verified (not yet tested)

## Unit Tests

- [x] All 15 unit test targets pass (100%)
- [x] DaemonSmokeTest
- [x] CoreTypesTests
- [x] EngineStructureTests
- [x] EngineApiTests
- [x] ProjectEngineFsTests
- [x] ComponentRegistryTests
- [x] ElectricalEngineTests
- [x] PowerEngineTests
- [x] DiagnosticsEngineTests
- [x] FirmwareEngineTests
- [x] SimulationRuntimeTests
- [x] NetworkEngineTests
- [x] PluginEngineTests
- [x] McpServerEngineTests
- [x] ImportExportEngineTests

## E2E Tests

- [x] E2E test target added (`e2e_engine_stack_tests`)
- [x] E2E tests labeled with `E2E` for CTest filtering
- [x] E2E_CreateRobotProject_ValidateAllEngines — full 10-engine lifecycle
- [x] E2E_ProjectRoundTrip_ExportImportReopen — export/import round-trip
- [x] E2E_McpBridge_ReadProjectAndDiagnostics — MCP bridge verified
- [x] E2E_InvalidProject_FailsSafelyAcrossEngines — graceful failure
- [x] E2E_PathTraversal_IsBlockedAcrossSecurityBoundaries — security boundaries
- [x] E2E_EngineSmokeAllMajorEngines — all engines construct and report status

## Security

- [x] McpSafetyPolicy blocks path traversal (`../../` patterns)
- [x] McpSafetyPolicy blocks absolute paths outside project root
- [x] McpServerEngine rejects unknown tool names with structured error
- [x] McpServerEngine rejects unknown resource URIs with structured error
- [x] ImportExportEngine rejects traversal paths in export/import requests
- [x] PluginEngine handles traversal paths without crashing
- [x] FirmwareEngine uses command + argv arrays (no shell interpolation)
- [x] All CLI commands validate arg count before use
- [x] No secrets or tokens logged anywhere
- [x] Local APIs bind to `127.0.0.1` only (documented)

## CLI and Machine-Readable Output

- [x] `--health` returns JSON
- [x] `--engines` returns JSON
- [x] `--version` works
- [x] `--help` lists all commands
- [x] `--json` flag parsed correctly
- [x] `validate-project --json` emits standard JSON envelope
- [x] `validate-electrical --json` emits standard JSON envelope
- [x] `diagnostics-summary --json` emits standard JSON envelope
- [x] All commands return exit code 0 on success, 1 on failure
- [ ] `--json` support for `power-report`, `network-topology`, `runtime-snapshot` (future)

## Project Export/Import

- [x] `export-project` copies project files into `.nxs` directory archive
- [x] `import-project` extracts `.nxs` archive into target directory
- [x] Round-trip preserves `nexus.project.json` and diagnostics
- [x] Import verifies archive structure before extraction
- [x] Export excludes cache and logs by default
- [x] Path traversal protection verified in E2E test

## MCP Bridge

- [x] `nexussim.project.get_metadata` tool works
- [x] `nexussim.components.search` tool works
- [x] `nexussim.electrical.validate` tool works
- [x] `nexussim.power.analyze` tool works
- [x] `nexussim.physical.validate` tool works
- [x] `nexussim.diagnostics.summary` tool works
- [x] `nexussim.project.validate` tool works
- [x] `nexussim.diagnostics.clear` tool works
- [x] `nexussim://project/metadata` resource works
- [x] `nexussim://project/schematic` resource works
- [x] `nexussim://project/diagnostics` resource works
- [x] Unknown tool/resource returns structured error (not crash)
- [x] Path traversal rejected with structured safety violation

## GitHub CI

- [x] `daemon-ci.yml` — CI on all branches and PRs
- [x] Windows MSYS2 UCRT64 job
- [x] Ubuntu GCC job
- [x] Debug and Release build types both tested
- [x] E2E tests run as part of CI
- [x] CTest logs uploaded on failure
- [x] Daemon health check job (post-build smoke test)
- [x] Static analysis job (cppcheck, non-blocking)
- [x] Repo sanity checks (no committed build artifacts)
- [x] `ci.yml` — TypeScript CI updated (uses actions@v4, node 20)
- [x] `cmake-multi-platform.yml` — Replaced MSVC with MSYS2 GCC on Windows

## UI Integration Docs

- [x] `docs/ui-integration/daemon-ui-contract.md` — all CLI commands documented
- [x] `docs/ui-integration/daemon-ui-contract.md` — JSON envelope shape defined
- [x] `docs/ui-integration/daemon-ui-contract.md` — engine-to-UI concept mapping
- [x] `docs/ui-integration/daemon-ui-contract.md` — stable vs. experimental fields
- [x] `docs/ui-integration/daemon-ui-contract.md` — recommended UI screens
- [x] `docs/ui-integration/frontend-adapter-plan.md` — CLI adapter implementation
- [x] `docs/ui-integration/frontend-adapter-plan.md` — Tauri/TypeScript adapter pattern
- [x] `docs/ui-integration/frontend-adapter-plan.md` — error handling guidance
- [x] `docs/ui-integration/frontend-adapter-plan.md` — streaming and file watcher plan

## Architecture Documentation

- [x] `docs/architecture/engine-stack.md` — Mermaid diagram
- [x] `docs/architecture/engine-stack.md` — Engine ownership table
- [x] `docs/architecture/engine-stack.md` — Architecture rules
- [x] `docs/architecture/engine-stack.md` — Data flow: validation pipeline
- [x] `docs/architecture/engine-stack.md` — Data flow: simulation
- [x] `docs/architecture/engine-stack.md` — Project directory layout
- [x] `docs/testing/e2e-testing.md` — E2E coverage and run instructions
- [x] `docs/github/ci.md` — CI workflow documentation

## Known Limitations

- PhysicalLayoutEngine does not persist layout to disk (in-memory only in this phase)
- `--json` mode not yet implemented for all commands (power-report, network-topology, runtime-snapshot planned)
- SimulationRuntime is not persistent across daemon invocations (stateless per CLI call)
- NetworkEngine save() persists topology, but no streaming events from NetworkEngine yet
- PluginEngine contributes data only — no code execution; plugin system is not complete
- No local HTTP/IPC server yet — UI must use CLI adapter pattern for MVP
- macOS Clang build not verified in CI

---

## Recommended Next Phase

**Start UI development.**

The engine stack is stable enough for UI integration to begin:
- All engines have stable public APIs
- JSON output mode exists for key UI-facing commands
- UI integration contract is documented
- E2E tests prove the full lifecycle works
- GitHub CI builds and tests on Windows + Ubuntu
- Security boundaries are tested and documented
