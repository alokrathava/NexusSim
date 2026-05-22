---
id: daemon-ui-flow
title: Daemon ↔ UI Flow
---

# Daemon ↔ UI Flow

How the React UI communicates with the C++ daemon.

---

## Three-Layer Bridge

```
React UI (TypeScript)
    ↓  invoke("invoke_daemon", { command, args, jsonMode })
Tauri Rust Bridge (commands.rs)
    ↓  Command::new(daemon_binary).arg(command).args(args)
nexussim_daemon (C++ binary)
    ↓  --json flag → stdout JSON envelope
```

**No HTTP. No WebSocket.** The daemon is a child process spawned by the Tauri Rust layer.

---

## Security Rules

The Tauri bridge enforces:
1. Command name validated against an **allowlist** before spawn
2. Args passed as discrete `Vec<String>` — no shell string concatenation
3. Daemon binds to `127.0.0.1` for any future HTTP mode
4. Session tokens required for future networked mode

---

## JSON-Native Commands

Commands that return a `DaemonResult<T>` JSON envelope (set in `daemonClient.ts`):

```typescript
const JSON_NATIVE_COMMANDS = new Set([
  "--health", "--engines",
  "create-project", "open-project", "validate-project",
  "validate-electrical", "validate-all",
  "diagnostics-summary", "runtime-snapshot", "network-topology",
])
```

All other commands return raw text output and are marked `@experimental` in `daemonCommands.ts`.

---

## DaemonResult Envelope

```json
{
  "success": true,
  "command": "create-project",
  "data": { "projectPath": "...", "project": {...}, "workspace": {...} },
  "errors": []
}
```

On failure:
```json
{
  "success": false,
  "command": "open-project",
  "data": null,
  "errors": [{ "code": "PROJECT_NOT_FOUND", "message": "No nexus.project.json in folder." }]
}
```

---

## Error Handling Contract

Every UI component that calls a daemon command must handle all three cases:

```typescript
const result = await daemonOpenProject(path)

if (result.success && result.data) {
  // happy path
} else {
  // result.errors[0]?.message — show in UI
  // Never crash, always surface typed error
}
```

If Tauri is not available (browser dev mode without `VITE_MOCK_DAEMON=true`), `invokeDaemon` returns a typed `DAEMON_UNAVAILABLE` failure — it does not throw.

---

## Adding a New Command

See [Adding a Daemon JSON Command](/developer/adding-daemon-json-command).
