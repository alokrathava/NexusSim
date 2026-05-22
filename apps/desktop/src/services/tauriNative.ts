/**
 * TypeScript wrappers for native Tauri commands (non-daemon).
 *
 * Uses the same __TAURI_INTERNALS__ pattern as daemonClient.ts so no extra
 * npm packages are required.  Commands are safe by design — see commands.rs.
 */

declare global {
  interface Window {
    __TAURI_INTERNALS__?: {
      invoke: (cmd: string, payload: Record<string, unknown>) => Promise<unknown>
    }
    __TAURI__?: {
      invoke: (cmd: string, payload: Record<string, unknown>) => Promise<unknown>
    }
  }
}

function getInvokeFn():
  | ((cmd: string, payload: Record<string, unknown>) => Promise<unknown>)
  | null {
  if (typeof window === 'undefined') return null
  if (window.__TAURI_INTERNALS__?.invoke) {
    return (cmd, payload) => window.__TAURI_INTERNALS__!.invoke(cmd, payload)
  }
  if (window.__TAURI__?.invoke) {
    return (cmd, payload) => window.__TAURI__!.invoke(cmd, payload)
  }
  return null
}

export function isTauriAvailable(): boolean {
  return getInvokeFn() !== null
}

/**
 * Opens a native folder browser dialog (Windows: PowerShell FolderBrowserDialog).
 * Returns the selected folder path, or null if cancelled or Tauri is unavailable.
 *
 * Cross-platform support requires tauri-plugin-dialog — tracked in mock-retirement-plan.md.
 */
export async function pickFolder(): Promise<string | null> {
  const invoke = getInvokeFn()
  if (!invoke) return null
  try {
    const result = await invoke('pick_folder', {})
    return typeof result === 'string' && result.length > 0 ? result : null
  } catch {
    return null
  }
}

export interface ToolchainStatus {
  id: string
  displayName: string
  available: boolean
  version?: string
}

/**
 * Detects installed toolchains by running --version on each tool.
 * Returns null when Tauri is unavailable (browser dev mode).
 */
export async function detectToolchains(): Promise<ToolchainStatus[] | null> {
  const invoke = getInvokeFn()
  if (!invoke) return null
  try {
    const result = await invoke('detect_toolchains', {})
    return result as ToolchainStatus[]
  } catch {
    return null
  }
}

/**
 * Safely reads a text file relative to a known project root.
 * Path traversal is blocked in the Rust layer.
 * Returns null on any error.
 */
export async function readProjectFile(
  projectRoot: string,
  relativePath: string,
): Promise<string | null> {
  const invoke = getInvokeFn()
  if (!invoke) return null
  try {
    const result = await invoke('read_project_file', {
      projectRoot,
      relativePath,
    })
    return typeof result === 'string' ? result : null
  } catch {
    return null
  }
}
