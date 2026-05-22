import { useCallback, useEffect, useState } from 'react'
import {
  PlusCircle, FolderOpen, Upload, Github,
  Wrench, Settings, ChevronRight,
  Cpu, Activity, Layers, Clock,
  AlertCircle, AlertTriangle, CheckCircle2,
  XCircle, X, Trash2,
} from 'lucide-react'
import { clsx } from 'clsx'
import { useProjectStore, type RecentProject } from '@/stores/project-store'
import { useUIStore } from '@/stores/ui-store'
import { openProject as daemonOpenProject } from '@/services/daemon/daemonCommands'
import { pickFolder, detectToolchains, isTauriAvailable, type ToolchainStatus } from '@/services/tauriNative'

// ── Utilities ─────────────────────────────────────────────────────────────────

function formatRelativeTime(isoDate: string): string {
  const diff = Date.now() - new Date(isoDate).getTime()
  const minutes = Math.floor(diff / 60_000)
  const hours = Math.floor(minutes / 60)
  const days = Math.floor(hours / 24)
  if (minutes < 1) return 'Just now'
  if (minutes < 60) return `${minutes}m ago`
  if (hours < 24) return `${hours}h ago`
  if (days === 1) return 'Yesterday'
  if (days < 7) return `${days} days ago`
  return new Date(isoDate).toLocaleDateString()
}

function shortenPath(path: string, maxLen = 46): string {
  if (path.length <= maxLen) return path
  const parts = path.replace(/\\/g, '/').split('/')
  if (parts.length <= 3) return path
  return `${parts[0]}/…/${parts[parts.length - 2]}/${parts[parts.length - 1]}`
}

// ── Sub-components ────────────────────────────────────────────────────────────

interface ActionButtonProps {
  icon: React.ReactNode
  label: string
  description?: string
  onClick: () => void
  primary?: boolean
  disabled?: boolean
  loading?: boolean
}

function ActionButton({ icon, label, description, onClick, primary, disabled, loading }: ActionButtonProps) {
  return (
    <button
      onClick={onClick}
      disabled={disabled || loading}
      className={clsx(
        'w-full flex items-center gap-3 px-3 py-2.5 rounded text-left transition-colors group',
        'disabled:opacity-40 disabled:cursor-not-allowed',
        primary
          ? 'bg-nx-blue/10 hover:bg-nx-blue/20 text-nx-blue border border-nx-blue/20 hover:border-nx-blue/40'
          : 'hover:bg-nx-panel-hov text-nx-text-2 hover:text-nx-text',
      )}
    >
      <span className={clsx('shrink-0', primary ? 'text-nx-blue' : 'text-nx-muted group-hover:text-nx-text-2')}>
        {icon}
      </span>
      <span className="flex flex-col min-w-0">
        <span className="text-xs font-medium leading-tight">
          {loading ? `${label}…` : label}
        </span>
        {description && (
          <span className="text-2xs text-nx-muted leading-tight mt-0.5">{description}</span>
        )}
      </span>
      <ChevronRight size={12} className="ml-auto shrink-0 opacity-0 group-hover:opacity-50" />
    </button>
  )
}

interface RecentProjectCardProps {
  project: RecentProject
  onOpen: (project: RecentProject) => void
  onRemove: (id: string) => void
}

function RecentProjectCard({ project, onOpen, onRemove }: RecentProjectCardProps) {
  const totalProblems = project.errorCount + project.warningCount
  const hasErrors = project.errorCount > 0

  return (
    <div
      className="group flex items-start gap-3 px-3 py-3 rounded border border-nx-border hover:border-nx-blue/30 hover:bg-nx-panel-hov cursor-pointer transition-colors"
      onClick={() => onOpen(project)}
    >
      <div className={clsx(
        'mt-0.5 w-8 h-8 rounded flex items-center justify-center text-xs font-bold shrink-0',
        project.engineStatus === 'ready'
          ? 'bg-nx-blue/10 text-nx-blue'
          : project.engineStatus === 'degraded'
            ? 'bg-nx-warning/10 text-nx-warning'
            : 'bg-nx-panel text-nx-muted',
      )}>
        {project.name.slice(0, 2).toUpperCase()}
      </div>

      <div className="flex-1 min-w-0">
        <span className="text-sm font-medium text-nx-text truncate block">{project.name}</span>
        <span className="text-2xs text-nx-muted font-mono truncate block" title={project.path}>
          {shortenPath(project.path)}
        </span>
        <div className="flex items-center gap-3 mt-1">
          <span className="flex items-center gap-1 text-2xs text-nx-muted">
            <Clock size={9} />{formatRelativeTime(project.lastOpened)}
          </span>
          {totalProblems > 0 ? (
            <span className={clsx('flex items-center gap-1 text-2xs', hasErrors ? 'text-nx-error' : 'text-nx-warning')}>
              {hasErrors ? <AlertCircle size={9} /> : <AlertTriangle size={9} />}
              {hasErrors ? `${project.errorCount} error${project.errorCount !== 1 ? 's' : ''}` : `${project.warningCount} warning${project.warningCount !== 1 ? 's' : ''}`}
            </span>
          ) : (
            <span className="flex items-center gap-1 text-2xs text-nx-success">
              <CheckCircle2 size={9} />No problems
            </span>
          )}
        </div>
      </div>

      <button
        className="shrink-0 opacity-0 group-hover:opacity-100 p-1 rounded text-nx-muted hover:text-nx-error transition-colors"
        onClick={(e) => { e.stopPropagation(); onRemove(project.id) }}
        title="Remove from recent"
      >
        <X size={12} />
      </button>
    </div>
  )
}

type StatusVariant = 'ok' | 'warn' | 'error' | 'missing' | 'checking'

function StatusRow({ label, variant, detail }: { label: string; variant: StatusVariant; detail?: string }) {
  const icons: Record<StatusVariant, React.ReactNode> = {
    ok:       <CheckCircle2 size={13} className="text-nx-success shrink-0" />,
    warn:     <AlertTriangle size={13} className="text-nx-warning shrink-0" />,
    error:    <XCircle size={13} className="text-nx-error shrink-0" />,
    missing:  <XCircle size={13} className="text-nx-muted shrink-0" />,
    checking: <Activity size={13} className="text-nx-info shrink-0 animate-pulse" />,
  }
  const labelColors: Record<StatusVariant, string> = {
    ok: 'text-nx-text-2', warn: 'text-nx-warning', error: 'text-nx-error',
    missing: 'text-nx-muted', checking: 'text-nx-text-2',
  }
  return (
    <div className="flex items-center gap-2 py-1">
      {icons[variant]}
      <span className={clsx('text-xs flex-1', labelColors[variant])}>{label}</span>
      {detail && <span className="text-2xs text-nx-muted">{detail}</span>}
    </div>
  )
}

// ── Main component ────────────────────────────────────────────────────────────

export function EmptyIdeState() {
  const { recentProjects, openProject: storeOpenProject, removeRecentProject, clearRecentProjects } = useProjectStore()
  const { daemonStatus, engineCount, engineTotal, setNewProjectWizardOpen, toggleSettings } = useUIStore()

  const [openingProject, setOpeningProject] = useState(false)
  const [openError, setOpenError] = useState<string | null>(null)

  const [toolchains, setToolchains] = useState<ToolchainStatus[] | null>(null)
  const [toolchainsChecking, setToolchainsChecking] = useState(true)
  const tauriAvailable = isTauriAvailable()

  useEffect(() => {
    let cancelled = false
    async function check() {
      const result = await detectToolchains()
      if (!cancelled) {
        setToolchains(result)
        setToolchainsChecking(false)
      }
    }
    void check()
    return () => { cancelled = true }
  }, [])

  const handleNewProject = useCallback(() => {
    setOpenError(null)
    setNewProjectWizardOpen(true)
  }, [setNewProjectWizardOpen])

  const handleOpenProject = useCallback(async () => {
    setOpenError(null)
    const folderPath = await pickFolder()
    if (!folderPath) return
    setOpeningProject(true)
    try {
      const result = await daemonOpenProject(folderPath)
      if (result.success && result.data) {
        storeOpenProject(result.data.projectPath, result.data.project.name)
      } else {
        setOpenError(
          result.errors[0]?.message ?? 'Failed to open project. Is this a valid NexusSim project folder?'
        )
      }
    } finally {
      setOpeningProject(false)
    }
  }, [storeOpenProject])

  const handleOpenRecent = useCallback((project: RecentProject) => {
    storeOpenProject(project.path, project.name)
  }, [storeOpenProject])

  const handleSettings = useCallback(() => {
    toggleSettings()
  }, [toggleSettings])

  const daemonVariant: StatusVariant =
    daemonStatus === 'ready' ? 'ok'
    : daemonStatus === 'degraded' ? 'warn'
    : daemonStatus === 'checking' ? 'checking'
    : 'error'

  const enginesVariant: StatusVariant =
    daemonStatus === 'checking' ? 'checking'
    : engineCount === engineTotal && engineTotal > 0 ? 'ok'
    : engineCount > 0 ? 'warn'
    : 'error'

  const missingToolchains = toolchains?.filter((t) => !t.available) ?? []

  return (
    <div className="flex h-full w-full overflow-hidden bg-nx-bg text-nx-text select-none">

      {/* Left — Actions (200px) */}
      <div className="w-[200px] shrink-0 flex flex-col border-r border-nx-border bg-nx-bg-2">
        <div className="px-4 pt-6 pb-4">
          <div className="flex items-center gap-2.5 mb-0.5">
            <div className="w-7 h-7 rounded-lg bg-nx-blue/10 border border-nx-blue/20 flex items-center justify-center">
              <Cpu size={14} className="text-nx-blue" />
            </div>
            <span className="text-sm font-bold tracking-tight">NexusSim</span>
          </div>
          <span className="text-2xs text-nx-muted pl-[36px]">No Project Open</span>
        </div>

        <div className="flex-1 px-2 pb-4 space-y-0.5 overflow-y-auto">
          <ActionButton
            icon={<PlusCircle size={14} />}
            label="New Project"
            description="Create a new project"
            onClick={handleNewProject}
            primary
          />
          <ActionButton
            icon={<FolderOpen size={14} />}
            label="Open Project"
            description={tauriAvailable ? 'Open an existing folder' : 'Requires desktop app'}
            onClick={() => { void handleOpenProject() }}
            loading={openingProject}
            disabled={!tauriAvailable || openingProject}
          />
          <ActionButton
            icon={<Upload size={14} />}
            label="Import .nxs"
            description="Import a NexusSim archive"
            onClick={() => { /* TODO: file picker for .nxs */ }}
            disabled
          />
          <ActionButton
            icon={<Github size={14} />}
            label="Clone from GitHub"
            description="Clone and open a repo"
            onClick={() => { /* TODO */ }}
            disabled
          />

          <div className="h-px bg-nx-border my-1.5 mx-1" />

          <ActionButton
            icon={<Wrench size={14} />}
            label="Toolchain Manager"
            description="Manage build tools"
            onClick={() => { /* TODO: navigate to toolchain panel */ }}
          />
          <ActionButton
            icon={<Settings size={14} />}
            label="Settings"
            description="Configure NexusSim"
            onClick={handleSettings}
          />
        </div>

        {missingToolchains.length > 0 && (
          <div className="mx-2 mb-3 px-3 py-2 rounded border border-nx-warning/20 bg-nx-warning/5">
            <p className="text-2xs text-nx-warning leading-relaxed">
              Some toolchains are missing. NexusSim can still design and simulate without them.
            </p>
          </div>
        )}
      </div>

      {/* Center — Recent Projects */}
      <div className="flex-1 flex flex-col min-w-0 overflow-hidden">
        <div className="flex items-center justify-between px-5 pt-5 pb-3 shrink-0">
          <h2 className="text-sm font-semibold">Recent Projects</h2>
          {recentProjects.length > 0 && (
            <button
              onClick={clearRecentProjects}
              className="flex items-center gap-1 text-2xs text-nx-muted hover:text-nx-error transition-colors"
            >
              <Trash2 size={11} />Clear All
            </button>
          )}
        </div>

        {openError && (
          <div className="mx-5 mb-3 px-3 py-2 rounded border border-nx-error/30 bg-nx-error/5 text-2xs text-nx-error flex items-start gap-2">
            <AlertCircle size={11} className="shrink-0 mt-0.5" />
            <span>{openError}</span>
            <button className="ml-auto shrink-0" onClick={() => setOpenError(null)}>
              <X size={11} />
            </button>
          </div>
        )}

        <div className="flex-1 overflow-y-auto px-5 pb-5">
          {recentProjects.length === 0 ? (
            <div className="flex flex-col items-center justify-center h-48 text-center">
              <Layers size={28} className="text-nx-muted mb-3" />
              <p className="text-sm text-nx-muted">No recent projects</p>
              <p className="text-2xs text-nx-muted mt-1">Create or open a project to get started</p>
            </div>
          ) : (
            <div className="space-y-2">
              {recentProjects.map((project) => (
                <RecentProjectCard
                  key={project.id}
                  project={project}
                  onOpen={handleOpenRecent}
                  onRemove={removeRecentProject}
                />
              ))}
            </div>
          )}
        </div>
      </div>

      {/* Right — Status (220px) */}
      <div className="w-[220px] shrink-0 flex flex-col border-l border-nx-border bg-nx-bg-2 overflow-y-auto">

        {/* Engine Stack */}
        <div className="px-4 pt-5 pb-2">
          <h3 className="text-2xs font-semibold text-nx-muted uppercase tracking-widest mb-2">
            Engine Stack
          </h3>
          <StatusRow
            label="Daemon"
            variant={daemonVariant}
            detail={daemonStatus === 'checking' ? undefined : daemonStatus}
          />
          <StatusRow
            label="C++ Engines"
            variant={enginesVariant}
            detail={daemonStatus !== 'checking' ? `${engineCount}/${engineTotal}` : undefined}
          />
        </div>

        <div className="mx-4 my-2 h-px bg-nx-border" />

        {/* Toolchains */}
        <div className="px-4 pb-4">
          <h3 className="text-2xs font-semibold text-nx-muted uppercase tracking-widest mb-2">
            Toolchains
          </h3>
          {!tauriAvailable ? (
            <p className="text-2xs text-nx-muted leading-relaxed">
              Toolchain detection requires the NexusSim desktop app.
            </p>
          ) : toolchainsChecking ? (
            <StatusRow label="Detecting toolchains…" variant="checking" />
          ) : toolchains === null ? (
            <p className="text-2xs text-nx-muted">Detection failed.</p>
          ) : toolchains.length === 0 ? (
            <p className="text-2xs text-nx-muted">No toolchains found.</p>
          ) : (
            toolchains.map((tc) => (
              <StatusRow
                key={tc.id}
                label={tc.displayName}
                variant={tc.available ? 'ok' : 'missing'}
                detail={tc.version ? tc.version.split('\n')[0].slice(0, 20) : tc.available ? undefined : 'Not found'}
              />
            ))
          )}
        </div>
      </div>
    </div>
  )
}
