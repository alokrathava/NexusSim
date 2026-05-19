# McpServerEngine — Architecture

## Overview

The **McpServerEngine** is the MCP (Model Context Protocol) bridge layer for NexusSim. It exposes safe, read-only (and controlled mutation) tools and resources so AI coding agents — Claude Code, Codex, GitHub Copilot-style agents — can inspect and modify NexusSim project data through structured operations.

The engine is implemented in C++ inside `daemon/` following the same engine-boundary rules as all other NexusSim engines. No transport-layer code is included — the engine produces and consumes JSON strings that a transport adapter (TypeScript MCP server, HTTP bridge, etc.) wraps in the MCP wire format.

---

## Architecture

```mermaid
flowchart TD
    AGENT[AI Coding Agent]
    MCP[McpServerEngine]
    POLICY[McpSafetyPolicy]
    PROJECT[ProjectEngine]
    COMPONENTS[ComponentRegistryEngine]
    ELECTRICAL[ElectricalEngine]
    POWER[PowerEngine]
    PHYSICAL[PhysicalLayoutEngine]
    DIAGNOSTICS[DiagnosticsEngine]

    AGENT --> MCP
    MCP --> POLICY
    MCP --> PROJECT
    MCP --> COMPONENTS
    MCP --> ELECTRICAL
    MCP --> POWER
    MCP --> PHYSICAL
    MCP --> DIAGNOSTICS
```

---

## Files

| Path | Role |
|---|---|
| `daemon/include/nexussim/mcp/McpTypes.hpp` | All protocol types: tools, resources, results, safety violations |
| `daemon/include/nexussim/mcp/McpSafetyPolicy.hpp` | Header-only safety checks: path traversal, absolute path, JSON validation |
| `daemon/include/nexussim/mcp/McpServerEngine.hpp` | Engine class declaration |
| `daemon/src/mcp/McpServerEngine.cpp` | Full implementation: tool handlers, resource handlers, dispatch |
| `daemon/tests/mcp_server_engine_tests.cpp` | 11 tests covering all surfaces |

---

## C++ API

```cpp
class McpServerEngine {
public:
    McpLoadResult loadProject(const std::filesystem::path& projectRoot);

    std::vector<McpToolDefinition>     listTools()     const;
    std::vector<McpResourceDefinition> listResources() const;

    McpToolResult     callTool(const McpToolCall& call);
    McpResourceResult readResource(const McpResourceRequest& request);
};
```

### Usage pattern

```cpp
nexussim::mcp::McpServerEngine engine;
engine.loadProject("/path/to/project");

// List available tools (MCP tools/list).
auto tools = engine.listTools();

// Call a tool (MCP tools/call).
McpToolCall call;
call.name      = "nexussim.diagnostics.summary";
call.inputJson = "{}";
auto result = engine.callTool(call);

// Read a resource (MCP resources/read).
auto resource = engine.readResource({"nexussim://project/metadata"});
```

---

## MVP Tools

| Tool name | Description |
|---|---|
| `nexussim.project.get_metadata` | Project name, ID, version, timestamps |
| `nexussim.components.search` | Search registry by category/name/tag/pinType |
| `nexussim.components.get` | Full component definition by ID |
| `nexussim.electrical.validate` | Electrical rule diagnostics |
| `nexussim.power.analyze` | Power/current/runtime analysis + diagnostics |
| `nexussim.physical.validate` | Physical layout rule diagnostics |
| `nexussim.diagnostics.summary` | Count by severity |
| `nexussim.project.validate` | Project structure + manifest validation |
| `nexussim.diagnostics.clear` | Clear saved diagnostics (safe mutation) |

---

## MVP Resources

| URI | Description |
|---|---|
| `nexussim://project/metadata` | Project manifest (name, ID, version) |
| `nexussim://project/schematic` | `hardware/schematic.json` content |
| `nexussim://project/topology` | `hardware/topology.json` content |
| `nexussim://project/physical-layout` | `physical/physical-layout.json` content |
| `nexussim://project/diagnostics` | All saved diagnostics |
| `nexussim://components/builtin` | All built-in component definitions |

---

## Safety Policy (McpSafetyPolicy)

```cpp
// Rejects relative paths that escape via ".."
McpSafetyPolicy::checkPathSafety(projectRoot, fs::path("../../etc/sensitive"));
// → safe=false, code="mcp.safety.path_traversal"

// Rejects absolute paths outside the project root
McpSafetyPolicy::checkPathSafety(projectRoot, fs::path("/etc/passwd"));
// → safe=false, code="mcp.safety.absolute_path_outside_root"

// Validates that tool input is a JSON object or array
McpSafetyPolicy::validateJsonInput("not json");
// → safe=false, code="mcp.safety.invalid_json"
```

All tool inputs are JSON-validated by the engine before dispatch. Unknown tools and unknown resource URIs return structured errors (never throw or crash).

Output is capped at 64 KiB per result to prevent agent context flooding.

---

## CLI Test Hooks

```bash
# List tools
nexussim-daemon mcp-list-tools <project-path>

# List resources
nexussim-daemon mcp-list-resources <project-path>

# Call a tool
nexussim-daemon mcp-call <project-path> nexussim.diagnostics.summary "{}"
nexussim-daemon mcp-call <project-path> nexussim.electrical.validate "{}"
nexussim-daemon mcp-call <project-path> nexussim.components.search '{"categoryPrefix":"Sensors"}'

# Read a resource
nexussim-daemon mcp-read-resource <project-path> nexussim://project/metadata
nexussim-daemon mcp-read-resource <project-path> nexussim://project/schematic
```

---

## Known Limitations (MVP)

- No MCP transport layer — the engine produces JSON strings only; the MCP wire format (JSON-RPC over stdio/SSE) is left to a future TypeScript/Rust adapter.
- Physical layout validate reads `physical/physical-layout.json` directly; PhysicalLayoutEngine does not have a `loadProject` method yet, so zone/placement deserialization is done inline.
- Component registry search loads from the default `registry/components/builtin-components.json`; project-local component overrides are not included.
- Output truncated at 64 KiB — large schematics may be summarized rather than returned in full.
- No streaming — large results are returned as a single JSON blob.
- `nexussim.diagnostics.clear` is the only mutation tool in MVP; hardware graph mutations are out of scope.

---

## Recommended Next Engine

**ImportExportEngine** — project export to BOM (CSV/JSON), problems report (Markdown/JSON), and schematic export for downstream tooling.
