import type { DaemonError, DaemonResult } from "./daemonTypes";

export const ErrorCodes = {
  DAEMON_UNAVAILABLE:   "DAEMON_UNAVAILABLE",
  INVOKE_FAILED:        "INVOKE_FAILED",
  JSON_PARSE_ERROR:     "JSON_PARSE_ERROR",
  TIMEOUT:              "TIMEOUT",
  NON_JSON_OUTPUT:      "NON_JSON_OUTPUT",
  UNKNOWN_COMMAND:      "UNKNOWN_COMMAND",
  INVALID_RESULT_SHAPE: "INVALID_RESULT_SHAPE",
  COMMAND_FAILED:       "COMMAND_FAILED",
  NOT_IMPLEMENTED:      "NOT_IMPLEMENTED",
} as const;

export type ErrorCode = (typeof ErrorCodes)[keyof typeof ErrorCodes];

export function makeDaemonError(
  code: string,
  message: string,
  details?: unknown,
): DaemonError {
  return { code, message, ...(details !== undefined ? { details } : {}) };
}

export function makeSuccessResult<T>(command: string, data: T, mock = false): DaemonResult<T> {
  return {
    success: true,
    command,
    data,
    errors: [],
    ...(mock ? { mockData: true } : {}),
  };
}

export function makeFailResult<T>(
  command: string,
  code: string,
  message: string,
  details?: unknown,
): DaemonResult<T> {
  return {
    success: false,
    command,
    data: null,
    errors: [makeDaemonError(code, message, details)],
  };
}

export function notImplementedResult<T>(command: string): DaemonResult<T> {
  return makeFailResult<T>(
    command,
    ErrorCodes.NOT_IMPLEMENTED,
    `'${command}' does not yet emit structured JSON. Enable mock mode (VITE_MOCK_DAEMON=true) for UI development.`,
  );
}

export function daemonUnavailableResult<T>(command: string): DaemonResult<T> {
  return makeFailResult<T>(
    command,
    ErrorCodes.DAEMON_UNAVAILABLE,
    "NexusSim daemon is not reachable. Ensure nexussim_daemon is running, or enable VITE_MOCK_DAEMON=true for development.",
  );
}
