# Daemon Adapter Contract

This document defines the TypeScript adapter layer that bridges the NexusSim
desktop UI with the C++ daemon. It is distinct from the low-level daemon CLI
reference in `docs/ui-integration/daemon-ui-contract.md`.

---

## Architecture

```
React Component / Feature Hook
        ↓  calls
Custom hook  (useHardwareTopology, useProblems, useIDEActions…)
        ↓  calls
daemonCommands.ts  (typed adapter functions)
        ↓  calls
daemonClient.ts  (invokeDaemon — one bridge function)
        ↓
Tauri invoke("invoke_daemon", { command, args, jsonMode })
        ↓
Rust commands.rs  (invoke_daemon)
        ↓
nexussim_daemon binary  (C++ daemon)
```

**No component may call `invokeDaemon` directly.** All daemon access goes through the typed functions in `daemonCommands.ts`.

---

## Adapter Files

| File | Responsibility |
|---|---|
| `services/daemon/daemonClient.ts` | Low-level Tauri invoke wrapper; handles JSON vs text mode |
| `services/daemon/daemonTypes.ts` | TypeScript interfaces mirroring daemon JSON contracts |
| `services/daemon/daemonErrors.ts` | Error code constants and result factory functions |
| `services/daemon/daemonCommands.ts` | One typed function per daemon command |
| `services/daemon/daemonMocks.ts` | Mock data returned when `VITE_MOCK_DAEMON=true` |

---

## Mock Mode

Set `VITE_MOCK_DAEMON=true` in `.env` to bypass the Tauri bridge and return mock data from `daemonMocks.ts`. This allows full UI development without the daemon binary.

Every `daemonCommands.ts` function checks `isMockMode()` before calling `invokeDaemon`:

```typescript
export async function validateElectrical(projectPath: string): Promise<DaemonResult<ValidateElectricalData>> {
  if (isMockMode()) {
    return makeSuccessResult("validate-electrical", mocks.mockValidateElectrical(), true);
  }
  return invokeDaemon<ValidateElectricalData>("validate-electrical", [projectPath]);
}
```

---

## DaemonResult Envelope

Every adapter function returns `DaemonResult<T>`:

```typescript
export interface DaemonResult<T> {
  success: boolean
  command: string
  data: T | null
  errors: DaemonError[]
  mockData?: boolean
}
```

Callers must check `result.success` before using `result.data`. Null data with `success: true` is valid for commands that produce no output.

---

## JSON-Native Commands

These commands emit a `DaemonResult` JSON envelope when called with `--json`. The client parses and returns the envelope directly:

| Command | TypeScript function |
|---|---|
| `--health` | `daemonHealth()` |
| `--engines` | `daemonEngines()` |
| `validate-project` | `validateProject(path)` |
| `validate-electrical` | `validateElectrical(path)` |
| `validate-all` | `validateAll(path)` |
| `diagnostics-summary` | `diagnosticsSummary(path)` |

---

## Experimental Commands

Commands marked `@experimental` in `daemonCommands.ts` return human-readable text output from the daemon. In mock mode they return typed mock data; in live mode they return the raw stdout as `data: string`. These will be upgraded to JSON-native in a future daemon release.

Current experimental commands include: `create-project`, `open-project`, `list-components`, `detect-firmware`, `runtime-start`, `runtime-snapshot`, and all network/plugin/MCP commands.

---

## Security Rules

1. Args are always passed as discrete string arrays — never concatenated shell strings.
2. Project files are never written from TypeScript. All project mutations route through daemon commands.
3. The daemon binds to `127.0.0.1` only.
4. Build commands (`build-firmware`) require explicit user confirmation in the UI before being called.
5. MCP tool inputs are serialized as pre-built JSON strings, never constructed via string interpolation.

---

## Lifecycle Hooks (IDE Shell Level)

These hooks are mounted once in `IDEShell.tsx` and write results into the global UI store:

| Hook | File | Purpose |
|---|---|---|
| `useDaemonStatus()` | `hooks/useDaemonStatus.ts` | Fetches daemon health on mount; updates `daemonStatus`, `engineCount`, `engineTotal` |
| `useLiveValidation(path)` | `hooks/useLiveValidation.ts` | Debounced `diagnostics-summary` call on project change; updates `diagnosticCounts` |

These hooks must not be mounted in individual panels. Their results are shared via the global `useUIStore`.

---

## IDE Actions (Toolbar / Menu Level)

`hooks/useIDEActions.ts` provides IDE-level actions for toolbar and menu handlers:

| Action | Daemon call | Store update |
|---|---|---|
| `validateProject()` | `validateAll(projectPath)` | `setDiagnosticCounts` + opens Problems panel |
| `startSimulation()` | `runtimeStart(projectPath)` | `setRuntimeStatus('running')` |
| `stopSimulation()` | (local only until daemon stop wired) | `setRuntimeStatus('stopped')` |

---

## Adding a New Command

1. Define the response type in `daemonTypes.ts`.
2. Add mock data in `daemonMocks.ts`.
3. Add a typed function in `daemonCommands.ts` following the `isMockMode()` guard pattern.
4. Add the command to `JSON_NATIVE_COMMANDS` in `daemonClient.ts` if it emits a JSON envelope.
5. Call the function from a feature hook — never directly from a component.
