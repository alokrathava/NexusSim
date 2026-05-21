import { useState, useEffect, useCallback } from 'react'
import { openUrl } from '@/utils/openUrl'
import {
  PlusCircle,
  FolderOpen,
  Upload,
  Github,
  Wrench,
  Settings,
  CheckCircle2,
  XCircle,
  AlertTriangle,
  AlertCircle,
  Clock,
  ChevronRight,
  Cpu,
  Activity,
  Layers,
  Zap,
  BookOpen,
  ExternalLink,
  X,
  Trash2,
} from 'lucide-react'
import { clsx } from 'clsx'
import { useProjectStore, type RecentProject } from '@/stores/project-store'
import { daemonHealth, daemonEngines } from '@/services/daemon/daemonCommands'
import type { DaemonHealth, DaemonEnginesData } from '@/services/daemon/daemonTypes'
import { NewProjectWizard } from '@/features/new-project-wizard/NewProjectWizard'

// ── Utilities ────────────────────────────────────────────────────────────────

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

function shortenPath(path: string, maxLen = 48): string {
  if (path.length <= maxLen) return path
  const parts = path.replace(/\\/g, '/').split('/')
  if (parts.length <= 3) return path
  return `${parts[0]}/…/${parts[parts.length - 2]}/${parts[parts.length - 1]}`
}

// ── Sub-components ───────────────────────────────────────────────────────────

interface ActionButtonProps {
  icon: React.ReactNode
  label: string
  description?: string
  onClick: () => void
  primary?: boolean
  disabled?: boolean
}

function ActionButton({ icon, label, description, onClick, primary, disabled }: ActionButtonProps) {
  return (
    <button
      onClick={onClick}
      disabled={disabled}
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
        <span className="text-xs font-medium leading-tight">{label}</span>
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
  const hasErrors = project.errorCount > 0
  const totalProblems = project.errorCount + project.warningCount

  return (
    <div
      className={clsx(
        'group flex items-start gap-3 px-3 py-3 rounded border cursor-pointer transition-colors',
        'border-nx-border hover:border-nx-blue/30 hover:bg-nx-panel-hov',
      )}
      onClick={() => onOpen(project)}
    >
      <div className="mt-0.5 shrink-0">
        <div className={clsx(
          'w-8 h-8 rounded flex items-center justify-center text-xs font-bold',
          project.engineStatus === 'ready'
            ? 'bg-nx-blue/10 text-nx-blue'
            : project.engineStatus === 'degraded'
              ? 'bg-nx-warning/10 text-nx-warning'
              : 'bg-nx-panel text-nx-muted',
        )}>
          {project.name.slice(0, 2).toUpperCase()}
        </div>
      </div>

      <div className="flex-1 min-w-0">
        <div className="flex items-center gap-2">
          <span className="text-sm font-medium text-nx-text truncate">{project.name}</span>
          {project.engineStatus === 'degraded' && (
            <span className="text-2xs px-1.5 py-0.5 rounded bg-nx-warning/10 text-nx-warning shrink-0">
              degraded
            </span>
          )}
        </div>
        <div className="flex items-center gap-1 mt-0.5">
          <span className="text-2xs text-nx-muted font-mono truncate" title={project.path}>
            {shortenPath(project.path)}
          </span>
        </div>
        <div className="flex items-center gap-3 mt-1.5">
          <span className="flex items-center gap-1 text-2xs text-nx-muted">
            <Clock size={9} />
            {formatRelativeTime(project.lastOpened)}
          </span>
          {totalProblems > 0 && (
            <span className={clsx(
              'flex items-center gap-1 text-2xs',
              hasErrors ? 'text-nx-error' : 'text-nx-warning',
            )}>
              {hasErrors
                ? <AlertCircle size={9} />
                : <AlertTriangle size={9} />}
              {hasErrors
                ? `${project.errorCount} error${project.errorCount !== 1 ? 's' : ''}`
                : `${project.warningCount} warning${project.warningCount !== 1 ? 's' : ''}`}
            </span>
          )}
          {totalProblems === 0 && (
            <span className="flex items-center gap-1 text-2xs text-nx-success">
              <CheckCircle2 size={9} />
              No problems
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

interface StatusRowProps {
  label: string
  variant: StatusVariant
  detail?: string
}

function StatusRow({ label, variant, detail }: StatusRowProps) {
  const icon: Record<StatusVariant, React.ReactNode> = {
    ok:       <CheckCircle2 size={13} className="text-nx-success shrink-0" />,
    warn:     <AlertTriangle size={13} className="text-nx-warning shrink-0" />,
    error:    <XCircle size={13} className="text-nx-error shrink-0" />,
    missing:  <XCircle size={13} className="text-nx-muted shrink-0" />,
    checking: <Activity size={13} className="text-nx-info shrink-0 animate-pulse" />,
  }
  const labelColor: Record<StatusVariant, string> = {
    ok:       'text-nx-text-2',
    warn:     'text-nx-warning',
    error:    'text-nx-error',
    missing:  'text-nx-muted',
    checking: 'text-nx-text-2',
  }
  return (
    <div className="flex items-center gap-2 py-1">
      {icon[variant]}
      <span className={clsx('text-xs flex-1', labelColor[variant])}>{label}</span>
      {detail && <span className="text-2xs text-nx-muted">{detail}</span>}
    </div>
  )
}

interface LinkRowProps {
  icon: React.ReactNode
  label: string
  href?: string
}

function LinkRow({ icon, label, href }: LinkRowProps) {
  return (
    <button
      className="w-full flex items-center gap-2 py-1.5 px-1 rounded text-left text-nx-text-2 hover:text-nx-blue hover:bg-nx-panel-hov transition-colors group"
      onClick={href ? () => { void openUrl(href) } : undefined}
    >
      <span className="text-nx-muted group-hover:text-nx-blue shrink-0">{icon}</span>
      <span className="text-xs">{label}</span>
      <ExternalLink size={10} className="ml-auto opacity-0 group-hover:opacity-60" />
    </button>
  )
}

// ── Mock toolchain detection ─────────────────────────────────────────────────

interface ToolchainEntry {
  name: string
  variant: StatusVariant
  detail?: string
}

const MOCK_TOOLCHAINS: ToolchainEntry[] = [
  { name: 'Git',          variant: 'ok',      detail: '2.47.0' },
  { name: 'CMake',        variant: 'ok',      detail: '3.31.4' },
  { name: 'PlatformIO',   variant: 'missing', detail: 'Not found' },
  { name: 'Arduino CLI',  variant: 'missing', detail: 'Not found' },
  { name: 'Python 3',     variant: 'ok',      detail: '3.12.3' },
]

// ── Main component ───────────────────────────────────────────────────────────

export function WelcomeScreen() {
  const { recentProjects, openProject, removeRecentProject, clearRecentProjects } = useProjectStore()

  const [health, setHealth] = useState<DaemonHealth | null>(null)
  const [engines, setEngines] = useState<DaemonEnginesData | null>(null)
  const [healthLoading, setHealthLoading] = useState(true)
  const [showWizard, setShowWizard] = useState(false)

  useEffect(() => {
    let cancelled = false
    async function fetchStatus() {
      const [healthRes, enginesRes] = await Promise.all([daemonHealth(), daemonEngines()])
      if (cancelled) return
      if (healthRes.success && healthRes.data) setHealth(healthRes.data)
      if (enginesRes.success && enginesRes.data) setEngines(enginesRes.data)
      setHealthLoading(false)
    }
    void fetchStatus()
    return () => { cancelled = true }
  }, [])

  const handleOpenRecent = useCallback(
    (project: RecentProject) => {
      openProject(project.path, project.name)
    },
    [openProject],
  )

  const handleNewProject = useCallback(() => {
    setShowWizard(true)
  }, [])

  const handleOpenProject = useCallback(() => {
    // TODO wire Tauri dialog.open() for file picker
    openProject('D:/Projects/NexusSim/OpenedProject', 'Opened Project')
  }, [openProject])

  const handleImport = useCallback(() => {
    // TODO wire Tauri dialog.open() filtering .nxs archives
  }, [])

  const handleCloneGithub = useCallback(() => {
    // TODO Task N — Clone from GitHub
  }, [])

  const handleToolchainManager = useCallback(() => {
    // TODO navigate to Toolchain Manager panel inside IDEShell
    openProject('__toolchain_manager__', 'Toolchain Manager')
  }, [openProject])

  const handleSettings = useCallback(() => {
    // TODO navigate to Settings panel inside IDEShell
    openProject('__settings__', 'Settings')
  }, [openProject])

  const daemonOk = health?.status === 'ok'
  const readyEngines = engines?.engines.filter((e) => e.state === 'Ready').length ?? 0
  const totalEngines = engines?.engines.length ?? 16
  const daemonVersion = health?.version ?? engines?.daemon.version ?? '0.1.0'

  const missingToolchains = MOCK_TOOLCHAINS.filter((t) => t.variant === 'missing')

  return (
    <div className="flex flex-col h-screen w-screen overflow-hidden bg-nx-bg text-nx-text select-none">
      {showWizard && <NewProjectWizard onClose={() => setShowWizard(false)} />}

      {/* ── Three-column body ────────────────────────────────────────────── */}
      <div className="flex flex-1 min-h-0">

        {/* Left — Branding + Actions (220px) */}
        <div className="w-[220px] shrink-0 flex flex-col border-r border-nx-border bg-nx-bg-2">
          {/* Brand */}
          <div className="px-5 pt-8 pb-6">
            <div className="flex items-center gap-2.5 mb-1">
              <div className="w-8 h-8 rounded-lg bg-nx-blue/10 border border-nx-blue/20 flex items-center justify-center">
                <Cpu size={16} className="text-nx-blue" />
              </div>
              <span className="text-base font-bold tracking-tight text-nx-text">NexusSim</span>
            </div>
            <span className="text-2xs text-nx-muted pl-[40px]">v{daemonVersion}</span>
          </div>

          {/* Primary actions */}
          <div className="flex-1 px-3 pb-4 space-y-1 overflow-y-auto">
            <ActionButton
              icon={<PlusCircle size={15} />}
              label="New Project"
              description="Create a new NexusSim project"
              onClick={handleNewProject}
              primary
            />
            <ActionButton
              icon={<FolderOpen size={15} />}
              label="Open Project"
              description="Open an existing project folder"
              onClick={handleOpenProject}
            />
            <ActionButton
              icon={<Upload size={15} />}
              label="Import .nxs"
              description="Import a NexusSim archive"
              onClick={handleImport}
            />
            <ActionButton
              icon={<Github size={15} />}
              label="Clone from GitHub"
              description="Clone and open a repository"
              onClick={handleCloneGithub}
              disabled
            />

            <div className="h-px bg-nx-border my-2" />

            <ActionButton
              icon={<Wrench size={15} />}
              label="Toolchain Manager"
              description="Manage firmware build tools"
              onClick={handleToolchainManager}
            />
            <ActionButton
              icon={<Settings size={15} />}
              label="Settings"
              description="Configure NexusSim"
              onClick={handleSettings}
            />
          </div>

          {/* Toolchain warning note */}
          {missingToolchains.length > 0 && (
            <div className="mx-3 mb-3 px-3 py-2.5 rounded border border-nx-warning/20 bg-nx-warning/5">
              <p className="text-2xs text-nx-warning leading-relaxed">
                NexusSim can design, validate, and simulate without firmware toolchains.
                Firmware build/upload requires additional tools.
              </p>
            </div>
          )}
        </div>

        {/* Center — Recent Projects */}
        <div className="flex-1 flex flex-col min-w-0 overflow-hidden">
          <div className="flex items-center justify-between px-6 pt-6 pb-4 shrink-0">
            <h2 className="text-sm font-semibold text-nx-text">Recent Projects</h2>
            {recentProjects.length > 0 && (
              <button
                onClick={clearRecentProjects}
                className="flex items-center gap-1 text-2xs text-nx-muted hover:text-nx-error transition-colors"
              >
                <Trash2 size={11} />
                Clear All
              </button>
            )}
          </div>

          <div className="flex-1 overflow-y-auto px-6 pb-6">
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

        {/* Right — Get Started + Status (260px) */}
        <div className="w-[260px] shrink-0 flex flex-col border-l border-nx-border bg-nx-bg-2 overflow-y-auto">
          {/* Get Started */}
          <div className="px-4 pt-6 pb-2">
            <h3 className="text-2xs font-semibold text-nx-muted uppercase tracking-widest mb-2">
              Get Started
            </h3>
            <div className="space-y-0.5">
              <LinkRow icon={<BookOpen size={13} />} label="Read the Documentation" />
              <LinkRow icon={<Zap size={13} />} label="Quick Start Tutorial" />
              <LinkRow icon={<Github size={13} />} label="View on GitHub" />
              <LinkRow icon={<Layers size={13} />} label="Component Reference" />
            </div>
          </div>

          <div className="mx-4 my-3 h-px bg-nx-border" />

          {/* Engine Stack */}
          <div className="px-4 pb-2">
            <h3 className="text-2xs font-semibold text-nx-muted uppercase tracking-widest mb-2">
              Engine Stack
            </h3>
            <StatusRow
              label="Daemon"
              variant={healthLoading ? 'checking' : daemonOk ? 'ok' : 'error'}
              detail={healthLoading ? undefined : health?.version}
            />
            <StatusRow
              label="C++ Engines"
              variant={
                healthLoading
                  ? 'checking'
                  : readyEngines === totalEngines
                    ? 'ok'
                    : readyEngines > 0
                      ? 'warn'
                      : 'error'
              }
              detail={healthLoading ? undefined : `${readyEngines}/${totalEngines} ready`}
            />
            <StatusRow
              label="Component Registry"
              variant={healthLoading ? 'checking' : daemonOk ? 'ok' : 'error'}
              detail={daemonOk ? '14 components' : undefined}
            />
            <StatusRow
              label="Simulation Runtime"
              variant={healthLoading ? 'checking' : daemonOk ? 'ok' : 'error'}
            />
          </div>

          <div className="mx-4 my-3 h-px bg-nx-border" />

          {/* Toolchains */}
          <div className="px-4 pb-4">
            <h3 className="text-2xs font-semibold text-nx-muted uppercase tracking-widest mb-2">
              Toolchains
            </h3>
            {MOCK_TOOLCHAINS.map((tc) => (
              <StatusRow key={tc.name} label={tc.name} variant={tc.variant} detail={tc.detail} />
            ))}
          </div>
        </div>
      </div>

      {/* ── Bottom status strip ──────────────────────────────────────────── */}
      <div className="flex items-center h-[24px] bg-nx-bg-2 border-t border-nx-border shrink-0 px-3 gap-3">
        <span className={clsx(
          'flex items-center gap-1 text-2xs',
          healthLoading
            ? 'text-nx-muted'
            : daemonOk
              ? 'text-nx-success'
              : 'text-nx-error',
        )}>
          <span className={clsx(
            'w-1.5 h-1.5 rounded-full',
            healthLoading ? 'bg-nx-muted animate-pulse' : daemonOk ? 'bg-nx-success' : 'bg-nx-error',
          )} />
          {healthLoading ? 'Connecting…' : daemonOk ? 'Daemon Ready' : 'Daemon Offline'}
        </span>

        <span className="w-px h-3 bg-nx-border" />

        <span className="text-2xs text-nx-muted flex items-center gap-1">
          <Cpu size={10} />
          {healthLoading ? '…' : `${readyEngines}/${totalEngines}`} Engines
        </span>

        {missingToolchains.length > 0 && (
          <>
            <span className="w-px h-3 bg-nx-border" />
            <span className="text-2xs text-nx-warning flex items-center gap-1">
              <AlertTriangle size={10} />
              {missingToolchains.map((t) => t.name).join(', ')} missing
            </span>
          </>
        )}

        <span className="ml-auto text-2xs text-nx-muted">
          NexusSim v{daemonVersion}
        </span>
      </div>
    </div>
  )
}
