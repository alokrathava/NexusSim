# Frontend Adapter Plan

This document defines how the future Tauri/React desktop UI should communicate
with the C++ daemon. The daemon is the source of truth. The frontend is a
consumer and display layer.

---

## Architecture Reminder

```
React UI (features/)
    ↓
TypeScript service layer (services/)
    ↓
Tauri command bridge (src-tauri/commands.rs)
    ↓
nexussim_daemon process (local C++ binary)
    ↓
Structured JSON result
    ↓
React UI displays result
```

---

## 1. CLI Adapter (Recommended MVP Path)

For MVP, invoke the daemon binary as a subprocess from Tauri commands.

### Tauri side (Rust)

```rust
#[tauri::command]
async fn daemon_call(command: String, args: Vec<String>) -> Result<String, String> {
    let output = std::process::Command::new("nexussim_daemon")
        .arg(&command)
        .args(&args)
        .arg("--json")
        .output()
        .map_err(|e| e.to_string())?;

    if output.status.success() || !output.stdout.is_empty() {
        Ok(String::from_utf8_lossy(&output.stdout).to_string())
    } else {
        Err(String::from_utf8_lossy(&output.stderr).to_string())
    }
}
```

### TypeScript side

```typescript
// services/daemon.ts
import { invoke } from "@tauri-apps/api/tauri";

interface DaemonResult<T> {
  success: boolean;
  command: string;
  data: T | null;
  errors: { code: string; message: string }[];
}

async function daemonCall<T>(command: string, args: string[]): Promise<DaemonResult<T>> {
  const raw = await invoke<string>("daemon_call", { command, args });
  return JSON.parse(raw) as DaemonResult<T>;
}

// Usage
export async function validateProject(projectPath: string) {
  return daemonCall<{ valid: boolean; errors: string[]; warnings: string[] }>(
    "validate-project",
    [projectPath]
  );
}

export async function diagnosticsSummary(projectPath: string) {
  return daemonCall<{
    total: number; fatal: number; errors: number;
    warnings: number; infos: number; hints: number; hasBlockers: boolean;
  }>("diagnostics-summary", [projectPath]);
}
```

---

## 2. Local IPC Option (Future)

For lower latency and streaming events, expose a local HTTP/IPC server from the
daemon bound to `127.0.0.1` only.

Endpoints:

```
GET  /health
POST /project/load      { "path": "..." }
POST /project/validate  { "path": "..." }
GET  /diagnostics?projectPath=...
POST /electrical/validate { "projectPath": "..." }
POST /simulation/start  { "projectPath": "..." }
POST /simulation/tick   { "projectPath": "...", "ms": 100 }
GET  /simulation/snapshot?projectPath=...
WS   /ws/runtime-events  (streaming simulation events)
```

Security constraints:
- Bind to `127.0.0.1` only — never `0.0.0.0`
- Session token in header
- Input validation on all POST bodies
- Rate limit risky operations

This is **not required for MVP**. Start with CLI adapter.

---

## 3. MCP Bridge Option

For AI agent integrations, the daemon's `McpServerEngine` provides a structured
tool/resource interface.

```
AI Agent (Claude, Cursor, etc.)
    ↓
MCP client calls nexussim_daemon mcp-call <project-path> <tool> <json>
    ↓
McpServerEngine.callTool() → structured JSON
    ↓
AI agent reads result
```

Available MCP tools: `nexussim.project.get_metadata`, `nexussim.components.search`,
`nexussim.electrical.validate`, `nexussim.power.analyze`, `nexussim.physical.validate`,
`nexussim.diagnostics.summary`, `nexussim.project.validate`, `nexussim.diagnostics.clear`

Available MCP resources: `nexussim://project/metadata`, `nexussim://project/schematic`,
`nexussim://project/topology`, `nexussim://project/physical-layout`,
`nexussim://project/diagnostics`, `nexussim://project/runtime`

---

## 4. Recommended MVP Implementation Path

```
Phase 1: CLI adapter via Tauri subprocess
  → Tauri command wraps nexussim_daemon --json calls
  → TypeScript service layer parses JSON envelope
  → Features use typed service functions

Phase 2: Add local HTTP API for streaming
  → Daemon binds /ws/runtime-events for simulation state push
  → UI subscribes to simulation events without polling

Phase 3: Add IPC for performance-critical paths
  → Named pipe or Unix socket for sub-millisecond round-trips
```

---

## 5. Error Handling in the Frontend

All daemon calls may fail. The TypeScript adapter must handle:

1. **Daemon not running** → `invoke()` throws; show "daemon unavailable" banner
2. **Command fails** → `success: false`; surface `errors[0].message` in UI
3. **JSON parse error** → Daemon output was not JSON; log and show generic error
4. **Timeout** → Apply a reasonable timeout (e.g., 10 seconds); cancel and retry

Never silently swallow daemon errors. Always surface them in the Problems Panel
or via an in-app notification.

---

## 6. Streaming Considerations

For the simulation panel, the UI needs real-time updates from the runtime. Options:

- **Polling**: Call `runtime-snapshot --json` on a timer (simplest, works for MVP)
- **WebSocket**: Daemon emits events via `/ws/runtime-events` (requires Phase 2)
- **Tauri events**: Daemon wrapper pushes Tauri events to the frontend window

MVP recommendation: Use polling at 60 Hz for the simulation panel display only.
Do not use polling for validation or project load.

---

## 7. File Watcher Considerations

When a user edits project files directly (e.g., modifies `hardware/schematic.json`),
the UI should re-validate automatically. Use the Tauri file watcher API to watch
the project directory and trigger re-validation on relevant file changes.

Files to watch:
- `nexus.project.json` → re-run `validate-project`
- `hardware/schematic.json` → re-run `validate-electrical`
- `simulation/diagnostics.json` → re-run `diagnostics-summary`
- `simulation/runtime.json` → re-start simulation if active

---

## 8. Security Constraints

- Never pass user-supplied strings directly into shell commands; use `Command::new` with explicit args
- Never expose daemon CLI to the network
- Always validate the `--json` output shape before using it in UI state
- Never write project files from TypeScript; always route mutations through the daemon
- Never store daemon output in localStorage or cookies
