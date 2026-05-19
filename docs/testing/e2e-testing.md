# E2E Engine Stack Testing

## What E2E Tests Cover

The NexusSim E2E tests in `daemon/tests/e2e/e2e_engine_stack_tests.cpp` exercise the
full multi-engine lifecycle using real temp directories (no mocks, no network).

| Test | What it verifies |
|---|---|
| `E2E_CreateRobotProject_ValidateAllEngines` | Full smart-robot project: ProjectEngine create → ComponentRegistry → ElectricalEngine add/save/validate → PowerEngine analyze/validate → PhysicalLayoutEngine zones/placements/validate → FirmwareEngine detect → SimulationRuntime start/tick/GPIO/sensor → NetworkEngine topology/BFS → DiagnosticsEngine add/save → McpServerEngine tools/resources |
| `E2E_ProjectRoundTrip_ExportImportReopen` | Export project archive → import into new directory → re-open with ProjectEngine → validate → confirm diagnostics round-tripped |
| `E2E_McpBridge_ReadProjectAndDiagnostics` | McpServerEngine reads real project metadata and diagnostics, calls multiple tools, rejects unknown tools/resources |
| `E2E_InvalidProject_FailsSafelyAcrossEngines` | All engines handle missing files, empty directories, and malformed projects without crashing |
| `E2E_PathTraversal_IsBlockedAcrossSecurityBoundaries` | McpSafetyPolicy, McpServerEngine, ImportExportEngine, and PluginEngine all reject path traversal attempts |
| `E2E_EngineSmokeAllMajorEngines` | Every engine constructs, reports a non-empty name, and reports a valid status |

## Running E2E Tests

```bash
# Run all tests (unit + E2E)
ctest --test-dir daemon/build --output-on-failure

# Run only E2E tests (by label)
ctest --test-dir daemon/build --output-on-failure -L E2E

# Build E2E test target only
cmake --build daemon/build --target e2e_engine_stack_tests

# Run E2E binary directly
./daemon/build/e2e_engine_stack_tests
```

## How Temp Projects Are Created

Each E2E test creates an isolated temp directory using `TempGuard`:

```cpp
struct TempGuard {
    fs::path path;
    explicit TempGuard(const std::string& suffix) {
        path = fs::temp_directory_path() / ("nexussim_e2e_" + suffix + "_" + std::to_string(std::rand()));
        fs::create_directories(path);
    }
    ~TempGuard() {
        std::error_code ec;
        fs::remove_all(path, ec);  // always cleans up
    }
};
```

The `scaffoldProject()` helper writes a valid `nexus.project.json` and all required subdirectories.  
The `scaffoldFirmware()` helper creates a minimal PlatformIO project under `firmware/esp32-main/`.  
The `scaffoldRuntime()` helper writes a `simulation/runtime.json` with ESP32 + LED + servo + ultrasonic components.

## Filesystem Safety Testing

The security test `E2E_PathTraversal_IsBlockedAcrossSecurityBoundaries` verifies:

- `McpSafetyPolicy::checkPathSafety()` rejects `../../secret` paths
- `McpServerEngine::readResource()` rejects unknown and malformed URIs
- `ImportExportEngine::importProjectArchive()` rejects archives at traversal paths
- `PluginEngine::discoverPlugins()` handles traversal paths without crashing

## CI Behavior

E2E tests run as part of the standard CTest run in GitHub Actions CI.  
They are labeled `E2E` so they can be filtered with `-L E2E`.  
They create and clean up temp directories inside the OS temp folder — no persistent side effects.

## Adding New E2E Tests

1. Add a new static function in `daemon/tests/e2e/e2e_engine_stack_tests.cpp`
2. Call it from `main()` at the bottom of the file
3. Use `TempGuard` for temp directory cleanup
4. Use `EXPECT(expr)` for assertions — failures print the failed expression and line number
5. Call `pass(testName)` at the end of each passing test
