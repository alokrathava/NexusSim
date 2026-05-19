# Daemon → UI Integration Contract

This document defines the stable interface between the NexusSim C++ daemon and
the future Tauri/React desktop UI. The daemon is the source of truth; the UI is
a consumer.

---

## 1. Current CLI Commands

All daemon commands follow this pattern:

```
nexussim_daemon <command> [args...] [--json] [--registry <path>]
```

### Project Commands

| Command | Args | Description |
|---|---|---|
| `create-project` | `<parent-dir> <name>` | Create a new NexusSim project |
| `open-project` | `<project-path>` | Open and verify an existing project |
| `validate-project` | `<project-path> [--json]` | Validate project structure |

### Component Registry

| Command | Args | Description |
|---|---|---|
| `list-components` | `[--registry <path>]` | List all loaded components |
| `search-components` | `[--category] [--tag] [--pin-type] [--name] [--registry]` | Search components |
| `show-component` | `<id> [--registry <path>]` | Show a component by ID |
| `validate-components` | `<project-path> [--registry <path>]` | Validate project components |

### Electrical Engine

| Command | Args | Description |
|---|---|---|
| `validate-electrical` | `<project-path> [--registry] [--json]` | Validate schematic electrical rules |
| `list-electrical-components` | `<project-path>` | List component instances |
| `list-nets` | `<project-path>` | List nets in schematic |

### Power Engine

| Command | Args | Description |
|---|---|---|
| `analyze-power` | `<project-path> [--registry]` | Analyze power consumption and runtime |
| `validate-power` | `<project-path> [--registry]` | Validate power architecture |
| `power-report` | `<project-path> [--registry]` | Full power report |

### Diagnostics

| Command | Args | Description |
|---|---|---|
| `diagnostics` | `<project-path>` | List all diagnostics sorted by severity |
| `diagnostics-summary` | `<project-path> [--json]` | Show diagnostic counts by severity |
| `clear-diagnostics` | `<project-path>` | Clear all saved diagnostics |

### Firmware

| Command | Args | Description |
|---|---|---|
| `detect-firmware` | `<project-path>` | Scan firmware/ for projects |
| `firmware-targets` | `<project-path>` | List firmware targets from runtime.json |
| `build-firmware` | `<project-path> <target-id>` | Build a firmware target |

### Simulation Runtime

| Command | Args | Description |
|---|---|---|
| `runtime-start` | `<project-path>` | Load, start, and snapshot runtime |
| `runtime-snapshot` | `<project-path>` | Snapshot current runtime state |
| `runtime-tick` | `<project-path> <ms>` | Start, tick for `<ms>` ms, snapshot |

### Network Engine

| Command | Args | Description |
|---|---|---|
| `validate-network` | `<project-path>` | Validate network topology |
| `network-topology` | `<project-path>` | Show networks and nodes |
| `network-path` | `<project-path> <from-id> <to-id>` | Resolve path between nodes |

### Plugin Engine

| Command | Args | Description |
|---|---|---|
| `list-plugins` | `<project-path>` | List enabled plugins |
| `discover-plugins` | `<plugin-directory>` | Discover plugins in a directory |
| `validate-plugins` | `<project-path>` | Validate enabled plugin manifests |

### MCP Engine

| Command | Args | Description |
|---|---|---|
| `mcp-list-tools` | `<project-path>` | List available MCP tools |
| `mcp-list-resources` | `<project-path>` | List available MCP resources |
| `mcp-call` | `<project-path> <tool-name> <json>` | Call an MCP tool |
| `mcp-read-resource` | `<project-path> <uri>` | Read an MCP resource |

### Import/Export

| Command | Args | Description |
|---|---|---|
| `export-project` | `<project-path> <archive-path>` | Export project to `.nxs` archive |
| `import-project` | `<archive-path> <target-parent-dir>` | Import `.nxs` archive |
| `export-diagnostics` | `<project-path> <output.json>` | Export diagnostics as JSON |

---

## 2. Machine-Readable JSON Output

Commands that accept `--json` emit a consistent envelope:

### Success

```json
{
  "success": true,
  "command": "validate-project",
  "data": {
    "valid": true,
    "projectPath": "/path/to/project",
    "errors": [],
    "warnings": []
  },
  "errors": []
}
```

### Failure

```json
{
  "success": false,
  "command": "validate-project",
  "data": {
    "valid": false,
    "projectPath": "/path/to/project",
    "errors": ["nexus.project.json not found."],
    "warnings": []
  },
  "errors": [
    { "code": "PROJECT_INVALID", "message": "Project validation failed." }
  ]
}
```

### Commands with `--json` support (current)

| Command | JSON data fields |
|---|---|
| `validate-project` | `valid`, `projectPath`, `errors[]`, `warnings[]` |
| `validate-electrical` | `valid`, `diagnostics[]` (with `severity`, `code`, `message`) |
| `diagnostics-summary` | `total`, `fatal`, `errors`, `warnings`, `infos`, `hints`, `hasBlockers` |

---

## 3. Engine-to-UI Concept Mapping

| Engine concept | UI panel | Key data |
|---|---|---|
| `ProjectManifest` | Project launcher, title bar | `project.name`, `project.id`, `project.version` |
| `ComponentDefinition` | Component browser | `id`, `name`, `category`, `pins[]`, `tags[]` |
| `ElectricalComponentInstance` | Hardware topology canvas | `instanceId`, `componentId`, `displayName` |
| `ElectricalNet` | Schematic view, net inspector | `netId`, `name`, `type`, `connections[]` |
| `Placement` | Physical layout view | `id`, `componentInstanceId`, `zoneId`, `role`, `position` |
| `PowerAnalysis` | Firmware/power panel | `typicalCurrentA`, `peakCurrentA`, `estimatedRuntimeMinutes` |
| `Diagnostic` | Problems panel | `severity`, `category`, `message`, `reason`, `suggestedFix`, `ruleId` |
| `DiagnosticSummary` | Problems panel header | `total`, `errors`, `warnings`, `hasBlockers` |
| `RuntimeStateSnapshot` | Simulation panel | `state`, `components[]`, `recentEvents[]` |
| `VirtualComponentState` | Virtual control board | `led`, `button`, `servo`, `dcMotor`, `ultrasonic` |
| `NetworkNode` + `VirtualNetwork` | Network topology panel | `instanceId`, `role`, `interfaces[]` |
| `PluginManifest` | Plugin manager | `pluginId`, `displayName`, `version`, `contributes` |
| `McpToolDefinition` | AI agent panel (future) | `name`, `description`, `inputSchema` |

---

## 4. Error Response Shape

All CLI commands emit errors to stderr in human mode. In `--json` mode, errors appear in the `errors` array:

```json
{
  "errors": [
    { "code": "ERROR_CODE", "message": "Human-readable description." }
  ]
}
```

### Common Error Codes

| Code | Meaning |
|---|---|
| `PROJECT_NOT_FOUND` | Project path does not exist |
| `PROJECT_INVALID` | Project validation failed |
| `ELECTRICAL_ERRORS` | Electrical validation produced errors |
| `mcp.project_root_not_found` | MCP project root does not exist |
| `mcp.safety.path_traversal` | MCP path traversal attempt blocked |
| `importexport.source_not_found` | Export source path does not exist |
| `importexport.archive_not_found` | Import archive does not exist |

---

## 5. Stable vs. Experimental Fields

### Stable (UI can rely on these)

- All `success`, `errorCode`, `errorMessage` fields on result structs
- `ProjectManifest.project.{id, name, version, createdAt, updatedAt}`
- `ElectricalComponentInstance.{instanceId, componentId, displayName}`
- `ElectricalNet.{netId, name, type, connections}`
- `Diagnostic.{severity, category, message, reason, suggestedFix, ruleId, sourceEngine}`
- `DiagnosticSummary.{total, errors, warnings, hasBlockers}`
- `RuntimeStateSnapshot.{state, currentTick, elapsedMs, components}`
- MCP tool names: `nexussim.project.get_metadata`, `nexussim.components.search`, `nexussim.electrical.validate`, `nexussim.power.analyze`, `nexussim.physical.validate`, `nexussim.diagnostics.summary`, `nexussim.project.validate`, `nexussim.diagnostics.clear`
- MCP resource URIs: `nexussim://project/metadata`, `nexussim://project/schematic`, `nexussim://project/topology`, `nexussim://project/physical-layout`, `nexussim://project/diagnostics`

### Experimental (subject to change)

- Physical layout zone/placement schema
- Network topology JSON schema
- Plugin contribution format
- Firmware build plan format
- `--json` output for commands beyond the three currently supported

---

## 6. Recommended UI Screens

| Screen | Key daemon calls |
|---|---|
| **Project launcher** | `open-project`, `validate-project --json`, `create-project` |
| **Component browser** | `list-components --registry`, `search-components`, `show-component` |
| **Hardware topology canvas** | `list-electrical-components`, `list-nets`, `validate-electrical --json` |
| **Electrical schematic view** | `list-nets`, `validate-electrical --json` |
| **Physical layout view** | Internal layout state (future: `physical-layout` JSON read) |
| **Firmware panel** | `detect-firmware`, `firmware-targets`, `build-firmware` |
| **Runtime simulation panel** | `runtime-start`, `runtime-snapshot`, `runtime-tick` |
| **Network topology panel** | `network-topology`, `validate-network`, `network-path` |
| **Problems panel** | `diagnostics-summary --json`, `diagnostics`, `clear-diagnostics` |
| **Plugin manager** | `list-plugins`, `validate-plugins`, `discover-plugins` |
| **Export / import panel** | `export-project`, `import-project`, `export-diagnostics` |
