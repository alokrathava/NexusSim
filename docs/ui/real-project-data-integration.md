# Real Project Data Integration

How each UI panel is connected (or will be connected) to real project data.

---

## Integration Pattern

Every panel that shows project data must follow this state machine:

```typescript
type PanelLoadState =
  | { kind: 'no-project' }
  | { kind: 'loading' }
  | { kind: 'data'; value: T }
  | { kind: 'empty' }        // project open but section is empty
  | { kind: 'pending-json' } // daemon command not yet JSON-native
  | { kind: 'error'; message: string }
```

The hook manages state transitions. The component renders each state.

---

## Panels Connected to Real Data (✅)

### Problems Panel
- Hook: `hooks/useLiveValidation.ts` + `features/problems/useProblems.ts`
- Source: `diagnostics-summary --json` (polling) + `validate-all --json` (manual)
- State: `DiagnosticsSummaryData` from daemon
- Empty state: "No problems found."

### Runtime Simulation
- Hook: `features/runtime-simulation/useRuntimeSimulation.ts`
- Source: `runtime-snapshot --json`
- State: `RuntimeSnapshotData` from daemon
- Empty state: "Simulation not started."

### Network Topology
- Hook: `features/network-topology/useNetworkTopology.ts`
- Source: `network-topology --json`
- State: `NetworkTopologyData` from daemon
- Empty state: "No networks configured."

### Toolchains (in EmptyIdeState + SettingsDialog)
- Source: `detect_toolchains` Tauri command
- State: `ToolchainStatus[]` from Rust
- Unavailable state: "Requires desktop app."

---

## Panels Pending Real Data (⏳)

### Hardware Topology
- **Planned source**: `read_project_file(root, 'hardware/topology.json')`
- **Parse**: `JSON.parse()` → `TopologyData` (typed interface)
- **Empty state**: "No hardware components added yet."
- **Pending state**: "Loading hardware topology…"
- **Blocker**: Panel hook wiring task

### Wiring Diagram
- **Planned source**: `read_project_file(root, 'hardware/schematic.json')`
- **Empty state**: "No wiring defined."

### Schematic Diagram
- **Planned source**: `read_project_file(root, 'hardware/schematic.json')`
- **Empty state**: "No schematic defined."

### Physical Layout
- **Planned source**: `read_project_file(root, 'physical/physical-layout.json')`
- **Empty state**: "No physical layout defined."

### Firmware Editor
- **Planned source**: `read_project_file(root, firmware target files)`
- **Discovery**: `detect-firmware --json` to list firmware targets
- **Empty state**: "No firmware targets configured."

### Project Explorer (file tree)
- **Planned source**: New `read_project_tree` Tauri command
- **Returns**: Recursive `TreeNode[]` with name, type, children, size
- **Blocker**: Tauri command not yet implemented
- **Interim**: Static expected structure rendered

### Component Library
- **Planned source**: `list-components --json` (not yet JSON-native)
- **Pending label**: "Pending daemon JSON support — component list coming soon"
- **Blocker**: Daemon command needs `--json` flag upgrade

### Power Analysis
- **Planned source**: `analyze-power --json` (not yet JSON-native)
- **Pending label**: "Pending daemon JSON support — power analysis coming soon"
- **Blocker**: Daemon command needs `--json` flag upgrade

---

## Safe File Read Pattern

When reading workspace files:

```typescript
// In a panel hook:
const content = await readProjectFile(activeProjectPath, 'hardware/topology.json')

if (content === null) {
  // Tauri not available or file read failed — show pending state
  setState({ kind: 'pending-json' })
  return
}

try {
  const data = JSON.parse(content) as TopologyData
  setState({ kind: 'data', value: data })
} catch {
  setState({ kind: 'error', message: 'Failed to parse topology.json' })
}
```

`readProjectFile` returns `null` when Tauri is unavailable — never throws.
The Rust side blocks path traversal, caps file size at 1 MiB, and rejects binary files.

---

## Daemon Workspace Paths

When a project is opened via `open-project --json`, the response includes all workspace file paths:

```typescript
interface ProjectWorkspaceFiles {
  hardwareDir: string
  topologyFile: string       // hardware/topology.json
  schematicFile: string      // hardware/schematic.json
  physicalLayoutFile: string // physical/physical-layout.json
  runtimeFile: string        // simulation/runtime.json
  diagnosticsFile: string    // simulation/diagnostics.json
  networkFile: string        // simulation/network.json
  // ...
}
```

These paths are the authoritative locations. Panels should use them rather than constructing paths manually.
The project store should be extended to store `workspacePaths: ProjectWorkspaceFiles | null` when a project is open.
