export type ActivityItem =
  | 'project'
  | 'components'
  | 'hardware'
  | 'firmware'
  | 'runtime'
  | 'network'
  | 'problems'
  | 'plugins'
  | 'mcp'
  | 'settings'

export type EditorTab =
  | 'hardware-topology'
  | 'wiring-diagram'
  | 'schematic'
  | 'physical-layout'
  | 'power-analysis'
  | 'firmware'
  | 'runtime-simulation'
  | 'network-topology'
  | 'diagnostics'

export type BottomTab =
  | 'problems'
  | 'build'
  | 'terminal'
  | 'runtime-events'
  | 'daemon-logs'
  | 'git'

/** Daemon connection health. */
export type DaemonStatus = 'checking' | 'ready' | 'degraded' | 'unavailable'

/** IDE simulation runtime state. */
export type RuntimeStatus = 'idle' | 'running' | 'paused' | 'stopped'

/** Snapshot of diagnostics counts, mirroring DiagnosticsSummaryData from the daemon. */
export interface DiagnosticCounts {
  total: number
  fatal: number
  errors: number
  warnings: number
  infos: number
  hints: number
  hasBlockers: boolean
}

export interface UIState {
  // ── Layout ────────────────────────────────────────────────────────────────
  activeActivity: ActivityItem
  leftPanelOpen: boolean
  rightPanelOpen: boolean
  bottomPanelOpen: boolean
  settingsOpen: boolean
  newProjectWizardOpen: boolean
  activeEditorTab: EditorTab
  activeBottomTab: BottomTab
  openEditorTabs: EditorTab[]

  // ── Daemon / engine state ─────────────────────────────────────────────────
  /** Current daemon health state. 'checking' until the first health call completes. */
  daemonStatus: DaemonStatus
  /** Number of engines reporting Ready state. */
  engineCount: number
  /** Total engines registered with the daemon. */
  engineTotal: number

  // ── Diagnostics summary ────────────────────────────────────────────────────
  /** Live-updated by useLiveValidation. Null when no project is open. */
  diagnosticCounts: DiagnosticCounts | null

  // ── Runtime ───────────────────────────────────────────────────────────────
  runtimeStatus: RuntimeStatus

  // ── Layout actions ────────────────────────────────────────────────────────
  setActiveActivity: (item: ActivityItem) => void
  toggleLeftPanel: () => void
  toggleRightPanel: () => void
  toggleBottomPanel: () => void
  toggleSettings: () => void
  setNewProjectWizardOpen: (open: boolean) => void
  setActiveEditorTab: (tab: EditorTab) => void
  openEditorTab: (tab: EditorTab) => void
  closeEditorTab: (tab: EditorTab) => void
  setActiveBottomTab: (tab: BottomTab) => void

  // ── Daemon / engine actions ───────────────────────────────────────────────
  setDaemonStatus: (status: DaemonStatus, engineCount?: number, engineTotal?: number) => void

  // ── Diagnostics actions ───────────────────────────────────────────────────
  setDiagnosticCounts: (counts: DiagnosticCounts | null) => void

  // ── Runtime actions ───────────────────────────────────────────────────────
  setRuntimeStatus: (status: RuntimeStatus) => void
}
