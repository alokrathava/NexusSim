# FirmwareEngine

The FirmwareEngine manages firmware project detection, target-to-hardware binding,
safe build command preparation, artifact discovery, and firmware binding validation.

It does **not** implement a compiler, emulator, or language server.

---

## Architecture

```mermaid
flowchart TD
    PROJECT[ProjectEngine]
    REGISTRY[ComponentRegistryEngine]
    ELECTRICAL[ElectricalEngine]
    FIRMWARE[FirmwareEngine]
    RUNTIME[SimulationRuntime]
    DIAGNOSTICS[DiagnosticsEngine]
    PLATFORMIO[PlatformIO]
    ARDUINO[Arduino CLI]
    FOLDER[workspace/firmware/]

    PROJECT --> FIRMWARE
    REGISTRY --> FIRMWARE
    ELECTRICAL --> FIRMWARE
    FIRMWARE --> PLATFORMIO
    FIRMWARE --> ARDUINO
    FIRMWARE --> RUNTIME
    FIRMWARE --> DIAGNOSTICS
    FOLDER --> FIRMWARE
```

---

## Location

```
daemon/include/nexussim/firmware/FirmwareTypes.hpp
daemon/include/nexussim/firmware/FirmwareEngine.hpp
daemon/src/firmware/FirmwareEngine.cpp
daemon/tests/firmware_engine_tests.cpp
```

---

## Responsibilities

| Responsibility | Detail |
|---|---|
| Firmware project detection | Scans `workspace/firmware/` sub-directories for PlatformIO, Arduino CLI, or CMake embedded projects |
| Target loading | Reads `simulation/runtime.json["targets"]` for existing firmware-to-instance bindings |
| Binding validation | Checks project paths, instance IDs, board IDs, artifact path safety, and framework recognition |
| Build plan creation | Builds a safe `FirmwareBuildCommand` (tool + argv array) without shell concatenation |
| Build execution | Executes the build tool if found in PATH; captures combined stdout+stderr |
| Artifact discovery | Checks for compiled output after a successful build |
| Diagnostics | Emits `FirmwareDiagnostic` for every validation or build failure |

---

## API

```cpp
class FirmwareEngine {
public:
    FirmwareLoadResult     loadProject(const std::filesystem::path& projectRoot);
    FirmwareDetectionResult detectFirmwareProjects() const;
    FirmwareValidationResult validateBindings() const;
    FirmwareBuildPlanResult  createBuildPlan(const std::string& targetId) const;
    FirmwareBuildResult      buildTarget(const std::string& targetId) const;
    std::vector<FirmwareTarget> listTargets() const;
};
```

---

## Firmware Metadata Format

Firmware targets are stored in `simulation/runtime.json` under `"targets"`:

```json
{
  "schemaVersion": "1.0.0",
  "runtimeState": "not_started",
  "targets": [
    {
      "targetId": "esp32-main",
      "instanceId": "mcu-1",
      "framework": "platformio",
      "projectPath": "firmware/esp32-main",
      "board": "esp32dev",
      "buildArtifact": ".pio/build/esp32dev/firmware.bin"
    }
  ]
}
```

`projectPath` may be absolute or relative to the project root.

---

## Detection Rules

| Signal | Detected Framework |
|---|---|
| `platformio.ini` present | PlatformIO |
| `*.ino` file present | Arduino CLI |
| `CMakeLists.txt` + `idf_component_register` / `pico_sdk_init` | CMake Embedded |
| None of the above | Unknown (warning emitted) |

---

## Validation Rules

| Rule | Code | Severity |
|---|---|---|
| `projectPath` is non-empty and exists | `firmware.missing_project_path` / `firmware.project_path_not_found` | Error |
| `instanceId` is non-empty | `firmware.missing_instance_binding` | Error |
| `board` is present | `firmware.missing_board` | Warning |
| `board` contains only safe characters | `firmware.invalid_board_id` | Error |
| `buildArtifact` does not escape `projectPath` | `firmware.unsafe_artifact_path` | Error |
| `framework` is recognized | `firmware.unknown_framework` | Warning |

---

## Build Commands

Build commands are constructed as a `(tool, argv[])` pair — never as a shell-interpolated
string. The tool name is validated against a whitelist before any subprocess is launched.

| Framework | Tool | Command |
|---|---|---|
| PlatformIO | `pio` | `pio run -e <board>` (in project dir) |
| Arduino CLI | `arduino-cli` | `arduino-cli compile --fqbn <board> <path>` |
| CMake Embedded | `cmake` | `cmake --build <path>/build` |

---

## CLI Commands

```bash
# Scan firmware/ directory and classify projects
nexussim_daemon detect-firmware <project-path>

# List configured targets from simulation/runtime.json
nexussim_daemon firmware-targets <project-path>

# Build a specific firmware target (requires tool in PATH)
nexussim_daemon build-firmware <project-path> <target-id>
```

---

## Security Properties

- Board IDs validated: `[a-zA-Z0-9._:-]` only.
- Tool names validated against a whitelist before any process launch.
- Build commands are `(tool, argv[])` pairs, not shell-interpolated strings.
- Artifact paths are resolved against the project directory to prevent traversal.
- Tool existence is checked by scanning PATH directories — no subprocess just for lookup.

---

## Known Limitations (MVP)

- `validateBindings()` cannot verify that `instanceId` maps to a real hardware graph node
  (that cross-check requires the `HardwareGraphEngine`).
- Deep board/framework compatibility validation against component metadata is deferred
  to when the `HardwareGraphEngine` integration is complete.
- CMake embedded detection relies on known CMake macro names; generic CMake projects
  that use different conventions will report `Unknown`.
