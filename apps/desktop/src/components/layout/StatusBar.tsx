import { AlertCircle, AlertTriangle, GitBranch, Cpu, Activity, PlugZap } from 'lucide-react'
import { clsx } from 'clsx'
import { useUIStore } from '@/stores/ui-store'

interface StatusItemProps {
  children: React.ReactNode
  variant?: 'default' | 'error' | 'warning' | 'success' | 'info'
  onClick?: () => void
}

function StatusItem({ children, variant = 'default', onClick }: StatusItemProps) {
  const colors = {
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

export function StatusBar() {
  const { toggleBottomPanel, setActiveBottomTab } = useUIStore()

  const openProblems = () => {
    setActiveBottomTab('problems')
    toggleBottomPanel()
  }

  return (
    <div className="flex items-center h-[24px] bg-nx-bg-2 border-t border-nx-border shrink-0 px-1 select-none">
      <div className="flex items-center h-full">
        <StatusItem variant="success">
          <span className="w-1.5 h-1.5 rounded-full bg-nx-success" />
          Daemon Ready
        </StatusItem>
        <StatusSep />
        <StatusItem variant="success">
          <Cpu size={10} />
          16 Engines Ready
        </StatusItem>
        <StatusSep />
        <StatusItem>
          <GitBranch size={10} />
          main
        </StatusItem>
        <StatusSep />
        <StatusItem variant="warning">
          <PlugZap size={10} />
          PlatformIO Missing
        </StatusItem>
      </div>

      <div className="ml-auto flex items-center h-full">
        <StatusItem variant="default" onClick={openProblems}>
          <AlertCircle size={10} />
          0 Errors
        </StatusItem>
        <StatusItem variant="warning" onClick={openProblems}>
          <AlertTriangle size={10} />
          2 Warnings
        </StatusItem>
        <StatusSep />
        <StatusItem>
          <Activity size={10} />
          Idle
        </StatusItem>
        <StatusSep />
        <StatusItem>
          <span className="font-mono">UTF-8</span>
        </StatusItem>
        <StatusItem>
          <span className="font-mono">LF</span>
        </StatusItem>
      </div>
    </div>
  )
}
