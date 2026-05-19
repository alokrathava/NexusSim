# ImportExportEngine

## Overview

The **ImportExportEngine** exports and imports NexusSim project data in safe, portable formats. It produces `.nxs` archive directories for full project portability and generates standalone JSON reports for diagnostics and the component registry.

## Architecture Position

```mermaid
flowchart TD
    PROJECT[ProjectEngine]
    DIAGNOSTICS[DiagnosticsEngine]
    COMPONENTS[ComponentRegistryEngine]
    IMPORTEXPORT[ImportExportEngine]
    ARCHIVE[Project Archive .nxs/]
    REPORTS[Exported Reports JSON]

    PROJECT --> IMPORTEXPORT
    DIAGNOSTICS --> IMPORTEXPORT
    COMPONENTS --> IMPORTEXPORT
    IMPORTEXPORT --> ARCHIVE
    IMPORTEXPORT --> REPORTS
```

## Location

```text
daemon/include/nexussim/importexport/ImportExportEngine.hpp
daemon/include/nexussim/importexport/ImportExportTypes.hpp
daemon/src/importexport/ImportExportEngine.cpp
```

## Archive Format

The `.nxs` archive is a directory (not a zip file) with the following structure:

```text
MyProject.nxs/
  nexussim-archive.json     ← archive manifest (version, project name, exportedAt)
  nexus.project.json        ← project manifest
  hardware/
    topology.json
    schematic.json
  physical/
    physical-layout.json
  simulation/
    runtime.json
    diagnostics.json
  firmware/
  components/
    local-components.json
  plugins/
    enabled-plugins.json
  assets/
```

Excluded by default:

- `.nexussim/` (cache and internal state)
- `logs/`

## API

```cpp
class ImportExportEngine {
public:
    ExportResult exportProjectArchive(const ExportProjectRequest& request);
    ImportResult importProjectArchive(const ImportProjectRequest& request);
    ExportResult exportDiagnosticsJson(const ExportDiagnosticsRequest& request);
    ExportResult exportComponentRegistryJson(const ExportComponentsRequest& request);
};
```

### ExportProjectRequest

| Field                | Type           | Default | Description                              |
|----------------------|----------------|---------|------------------------------------------|
| `sourceProjectPath`  | `fs::path`     | —       | Path to the project root                 |
| `targetPath`         | `fs::path`     | —       | Output archive directory (e.g. `Foo.nxs/`) |
| `overwriteIfExists`  | `bool`         | `false` | Overwrite existing archive               |
| `excludeCache`       | `bool`         | `true`  | Exclude `.nexussim/` directory           |
| `excludeLogs`        | `bool`         | `true`  | Exclude `logs/` directory                |

### ImportProjectRequest

| Field              | Type       | Default | Description                              |
|--------------------|------------|---------|------------------------------------------|
| `archivePath`      | `fs::path` | —       | Source `.nxs` archive directory          |
| `targetParentDir`  | `fs::path` | —       | Parent directory to import the project into |
| `overwriteIfExists`| `bool`     | `false` | Overwrite existing project directory     |

## Safety

- **Path traversal blocked**: every file copied during import is verified to remain inside the target directory using lexical path normalization. An archive entry that escapes the target root returns an `importexport.path_traversal` error.
- **Overwrite gated**: without `overwriteIfExists = true`, the engine refuses to clobber an existing target.
- **Partial import rollback**: on any failure after the target directory is created, the engine removes the partial target tree.
- **Project validation before export**: the source project is validated with `ProjectEngine::validateProject` before any files are written.
- **Archive manifest required for import**: `nexussim-archive.json` must exist and be parseable in any `.nxs` archive.

## CLI Commands

```bash
# Export a project to a portable archive
nexussim_daemon export-project "D:/Projects/TestRobot" "D:/Exports/TestRobot.nxs"

# Import a .nxs archive into a parent directory
nexussim_daemon import-project "D:/Exports/TestRobot.nxs" "D:/Projects"

# Export diagnostics to JSON
nexussim_daemon export-diagnostics "D:/Projects/TestRobot" "D:/Reports/diagnostics.json"
```

## Tests

```bash
cd daemon
cmake -B build
cmake --build build
ctest --test-dir build --output-on-failure -R ImportExportEngineTests
```

Tests cover:

1. Export valid project
2. Import valid project (round-trip)
3. Reject invalid project export
4. Reject overwrite without flag
5. Overwrite with flag
6. Exclude cache and logs by default
7. Preserve metadata (archive manifest content)
8. Import rejects non-archive directory
9. Export diagnostics JSON
10. Export component registry JSON
11. Import failure returns structured error
