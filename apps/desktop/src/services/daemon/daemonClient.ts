/// <reference types="vite/client" />

import type { DaemonResult } from "./daemonTypes";
import { ErrorCodes, makeFailResult } from "./daemonErrors";

// Extend window with Tauri's injection points so we don't need @tauri-apps/api
// as a hard dependency before the Tauri scaffold is in place.
declare global {
  interface Window {
    /** Tauri v2 internals */
    __TAURI_INTERNALS__?: {
      invoke: (cmd: string, payload: Record<string, unknown>) => Promise<unknown>;
    };
    /** Tauri v1 global */
    __TAURI__?: {
      invoke: (cmd: string, payload: Record<string, unknown>) => Promise<unknown>;
    };
  }
}

/** Raw payload forwarded to the `invoke_daemon` Tauri command. */
interface InvokeDaemonPayload {
  command: string;
  args: string[];
  jsonMode: boolean;
}

/** What `invoke_daemon` in commands.rs returns. */
interface TauriDaemonResponse {
  stdout: string;
  exitCode: number;
}

// Commands where the daemon emits a DaemonResult JSON envelope when --json is present.
const JSON_NATIVE_COMMANDS = new Set([
  "--health",
  "--engines",
  "create-project",
  "open-project",
  "validate-project",
  "validate-electrical",
  "validate-all",
  "diagnostics-summary",
  "runtime-snapshot",
  "network-topology",
]);

function getInvokeFn():
  | ((cmd: string, payload: Record<string, unknown>) => Promise<unknown>)
  | null {
  if (typeof window === "undefined") return null;
  if (window.__TAURI_INTERNALS__?.invoke) {
    return (cmd, payload) => window.__TAURI_INTERNALS__!.invoke(cmd, payload);
  }
  if (window.__TAURI__?.invoke) {
    return (cmd, payload) => window.__TAURI__!.invoke(cmd, payload);
  }
  return null;
}

export function isTauriAvailable(): boolean {
  return getInvokeFn() !== null;
}

/**
 * Invoke a nexussim_daemon command via the Tauri bridge.
 *
 * - For JSON-native commands the daemon emits a DaemonResult envelope; we parse
 *   and return it directly.
 * - For all other commands (human-readable output) the daemon stdout is returned
 *   as `data: string`. These commands are marked experimental in daemonCommands.ts.
 *
 * Never concatenates shell strings — all args are passed as a discrete array to
 * the Rust `Command::new()` invocation in commands.rs.
 */
export async function invokeDaemon<T>(
  command: string,
  args: string[] = [],
): Promise<DaemonResult<T>> {
  const invoke = getInvokeFn();
  if (!invoke) {
    return makeFailResult<T>(
      command,
      ErrorCodes.DAEMON_UNAVAILABLE,
      "Tauri runtime is not available. Run inside the NexusSim desktop app or set VITE_MOCK_DAEMON=true.",
    );
  }

  const jsonMode = JSON_NATIVE_COMMANDS.has(command);
  const payload: InvokeDaemonPayload = { command, args, jsonMode };

  let response: TauriDaemonResponse;
  try {
    response = (await invoke("invoke_daemon", payload as unknown as Record<string, unknown>)) as TauriDaemonResponse;
  } catch (err) {
    return makeFailResult<T>(
      command,
      ErrorCodes.INVOKE_FAILED,
      `Failed to invoke daemon command '${command}'.`,
      err,
    );
  }

  if (jsonMode) {
    let parsed: unknown;
    try {
      parsed = JSON.parse(response.stdout);
    } catch (err) {
      return makeFailResult<T>(
        command,
        ErrorCodes.JSON_PARSE_ERROR,
        `Daemon returned non-JSON output for command '${command}'.`,
        { raw: response.stdout, error: err },
      );
    }

    const envelope = parsed as DaemonResult<T>;
    if (
      typeof envelope !== "object" ||
      envelope === null ||
      typeof envelope.success !== "boolean"
    ) {
      return makeFailResult<T>(
        command,
        ErrorCodes.INVALID_RESULT_SHAPE,
        "Daemon JSON does not match the expected DaemonResult envelope.",
        { raw: response.stdout },
      );
    }
    return envelope;
  }

  // Non-JSON command: wrap raw stdout as string data.
  if (response.exitCode !== 0) {
    return makeFailResult<T>(
      command,
      ErrorCodes.COMMAND_FAILED,
      `Daemon command '${command}' exited with code ${response.exitCode}.`,
      { stdout: response.stdout },
    );
  }

  return {
    success: true,
    command,
    data: response.stdout as unknown as T,
    errors: [],
  };
}

/** Whether mock mode is active (set VITE_MOCK_DAEMON=true in .env). */
export function isMockMode(): boolean {
  // eslint-disable-next-line @typescript-eslint/no-unnecessary-condition
  return (import.meta.env?.VITE_MOCK_DAEMON as string | undefined) === "true";
}
