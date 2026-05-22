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

/** One node in the filesystem tree returned by read_project_tree. */
export interface FsNode {
  name: string
  /** Relative path from the project root, always forward-slash separated. */
  relativePath: string
  kind: 'file' | 'dir'
  children: FsNode[]
}

/**
 * Walks the project root directory and returns a structured filesystem tree.
 * Hidden entries and noise dirs (node_modules, .git, …) are excluded.
 * Returns null when Tauri is unavailable (browser dev mode).
 */
export async function readProjectTree(projectRoot: string): Promise<FsNode | null> {
  const invoke = getInvokeFn()
  if (!invoke) return null
  try {
    const result = await invoke('read_project_tree', { projectRoot })
    return result as FsNode
  } catch {
    return null
  }
}

// ── Git integration ──────────────────────────────────────────────────────────

export interface GitFileChange {
  path: string
  /** "M" | "A" | "D" | "R" | "?" */
  status: string
  staged: boolean
}

export interface GitCommitEntry {
  hash: string
  message: string
  author: string
  date: string
}

export interface GitStatusResult {
  changes: GitFileChange[]
  branch: string
  branches: string[]
}

/** Run `git status --porcelain` in the project root. Returns null if Tauri is unavailable. */
export async function gitStatus(projectRoot: string): Promise<GitStatusResult | null> {
  const invoke = getInvokeFn()
  if (!invoke) return null
  try {
    return (await invoke('git_status', { projectRoot })) as GitStatusResult
  } catch {
    return null
  }
}

/** Return the 20 most recent commits. Returns null if Tauri is unavailable. */
export async function gitLog(projectRoot: string): Promise<GitCommitEntry[] | null> {
  const invoke = getInvokeFn()
  if (!invoke) return null
  try {
    return (await invoke('git_log', { projectRoot })) as GitCommitEntry[]
  } catch {
    return null
  }
}

/** Stage a single file. Returns true on success. */
export async function gitStage(projectRoot: string, relativePath: string): Promise<boolean> {
  const invoke = getInvokeFn()
  if (!invoke) return false
  try {
    await invoke('git_stage', { projectRoot, relativePath })
    return true
  } catch {
    return false
  }
}

/** Unstage a single file. Returns true on success. */
export async function gitUnstage(projectRoot: string, relativePath: string): Promise<boolean> {
  const invoke = getInvokeFn()
  if (!invoke) return false
  try {
    await invoke('git_unstage', { projectRoot, relativePath })
    return true
  } catch {
    return false
  }
}

/** Stage all changes (`git add -A`). Returns true on success. */
export async function gitStageAll(projectRoot: string): Promise<boolean> {
  const invoke = getInvokeFn()
  if (!invoke) return false
  try {
    await invoke('git_stage_all', { projectRoot })
    return true
  } catch {
    return false
  }
}

/** Unstage all changes. Returns true on success. */
export async function gitUnstageAll(projectRoot: string): Promise<boolean> {
  const invoke = getInvokeFn()
  if (!invoke) return false
  try {
    await invoke('git_unstage_all', { projectRoot })
    return true
  } catch {
    return false
  }
}

/** Create a commit. Returns `{ ok, output }`. */
export async function gitCommit(
  projectRoot: string,
  message: string,
): Promise<{ ok: boolean; output: string }> {
  const invoke = getInvokeFn()
  if (!invoke) return { ok: false, output: 'Tauri not available' }
  try {
    const result = await invoke('git_commit', { projectRoot, message })
    return { ok: true, output: result as string }
  } catch (e) {
    return { ok: false, output: String(e) }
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
