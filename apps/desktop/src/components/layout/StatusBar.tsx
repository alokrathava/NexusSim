import { AlertCircle, AlertTriangle, GitBranch, Cpu, Activity, PlugZap } from 'lucide-react'
import { clsx } from 'clsx'
import { useUIStore } from '@/stores/ui-store'
import { useProjectStore } from '@/stores/project-store'
import type { DaemonStatus } from '@/types/ui'

type StatusVariant = 'default' | 'error' | 'warning' | 'success' | 'info'

interface StatusItemProps {
  children: React.ReactNode
  variant?: StatusVariant
  onClick?: () => void
}

function daemonVariant(status: DaemonStatus): StatusVariant {
  switch (status) {
    case 'ready':       return 'success'
    case 'degraded':    return 'warning'
    case 'unavailable': return 'error'
    default:            return 'default'
  }
}

function StatusItem({ children, variant = 'default', onClick }: StatusItemProps) {
  const colors: Record<StatusVariant, string> = {
    default: 'text-nx-muted hover:text-nx-text-2',
    error:   'text-nx-error hover:bg-nx-error/10',
    warning: 'text-nx-warning hover:bg-nx-warning/10',
    success: 'text-nx-success hover:text-nx-success',
    info:    'text-nx-info hover:text-nx-blue',
  }
  return (
    <button
      onClick={onClick}
      className={clsx(
        'flex items-center gap-1 px-2 h-full text-2xs transition-colors select-none',
        colors[variant],
        onClick ? 'cursor-pointer' : 'cursor-default',
      )}
    >
      {children}
    </button>
  )
}

function StatusSep() {
  return <div className="w-px h-3 bg-nx-border mx-0.5" />
}

const DAEMON_LABEL: Record<DaemonStatus, string> = {
  checking:    'Connecting…',
  ready:       'Daemon Ready',
  degraded:    'Daemon Degraded',
  unavailable: 'Daemon Offline',
}

const DAEMON_DOT: Record<DaemonStatus, string> = {
  checking:    'bg-nx-muted animate-pulse',
  ready:       'bg-nx-success',
  degraded:    'bg-nx-warning',
  unavailable: 'bg-nx-error',
}

const RUNTIME_LABEL: Record<string, string> = {
  idle:    'Idle',
  running: 'Simulating',
  paused:  'Paused',
  stopped: 'Stopped',
}

export function StatusBar() {
  const {
    toggleBottomPanel, setActiveBottomTab, bottomPanelOpen,
    daemonStatus, engineCount, engineTotal,
    diagnosticCounts, runtimeStatus,
  } = useUIStore()

  const activeProjectName = useProjectStore((s) => s.activeProjectName)

  const openProblems = () => {
    setActiveBottomTab('problems')
    if (!bottomPanelOpen) toggleBottomPanel()
  }

  const errorCount = (diagnosticCounts?.errors ?? 0) + (diagnosticCounts?.fatal ?? 0)
  const warningCount = diagnosticCounts?.warnings ?? 0

  return (
    <div className="flex items-center h-[24px] bg-nx-bg-2 border-t border-nx-border shrink-0 px-1 select-none">
      {/* Left group */}
      <div className="flex items-center h-full">
        <StatusItem variant={daemonVariant(daemonStatus)}>
          <span className={clsx('w-1.5 h-1.5 rounded-full shrink-0', DAEMON_DOT[daemonStatus])} />
          {DAEMON_LABEL[daemonStatus]}
        </StatusItem>

        {engineTotal > 0 && (
          <>
            <StatusSep />
            <StatusItem variant={engineCount === engineTotal ? 'success' : 'warning'}>
              <Cpu size={10} />
              {engineCount}/{engineTotal} Engines
            </StatusItem>
          </>
        )}

        {activeProjectName && (
          <>
            <StatusSep />
            <StatusItem>
              <GitBranch size={10} />
              {activeProjectName}
            </StatusItem>
          </>
        )}

        <StatusSep />
        <StatusItem variant="warning">
          <PlugZap size={10} />
          PlatformIO Missing
        </StatusItem>
      </div>

      {/* Right group */}
      <div className="ml-auto flex items-center h-full">
        <StatusItem variant={errorCount > 0 ? 'error' : 'default'} onClick={openProblems}>
          <AlertCircle size={10} />
          {errorCount} Error{errorCount !== 1 ? 's' : ''}
        </StatusItem>
        <StatusItem variant={warningCount > 0 ? 'warning' : 'default'} onClick={openProblems}>
          <AlertTriangle size={10} />
          {warningCount} Warning{warningCount !== 1 ? 's' : ''}
        </StatusItem>

        <StatusSep />

        <StatusItem>
          <Activity size={10} />
          {RUNTIME_LABEL[runtimeStatus] ?? 'Idle'}
        </StatusItem>

        <StatusSep />
        <StatusItem><span className="font-mono">UTF-8</span></StatusItem>
        <StatusItem><span className="font-mono">LF</span></StatusItem>
      </div>
    </div>
  )
}
