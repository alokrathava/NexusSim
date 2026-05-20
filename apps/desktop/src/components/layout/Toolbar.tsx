import {
  FolderOpen, CheckSquare, Play, Square, ChevronDown,
  GitBranch, Cpu, RefreshCw,
} from 'lucide-react'
import { clsx } from 'clsx'

interface ToolbarButtonProps {
  icon: React.ReactNode
  label: string
  onClick?: () => void
  variant?: 'default' | 'primary' | 'danger'
  disabled?: boolean
}

function ToolbarButton({ icon, label, onClick, variant = 'default', disabled }: ToolbarButtonProps) {
  return (
    <button
      onClick={onClick}
      disabled={disabled}
      title={label}
      className={clsx(
        'flex items-center gap-1.5 px-2.5 h-7 rounded text-xs font-medium transition-colors',
        'border border-transparent',
        disabled && 'opacity-40 cursor-not-allowed',
        !disabled && variant === 'default' && 'text-nx-text-2 hover:text-nx-text hover:bg-nx-panel-hov',
        !disabled && variant === 'primary' && 'text-nx-blue hover:bg-nx-panel-hov border-nx-blue/20',
        !disabled && variant === 'danger' && 'text-nx-error hover:bg-nx-error/10',
      )}
    >
      <span className="w-4 h-4 shrink-0">{icon}</span>
      <span className="hidden md:inline">{label}</span>
    </button>
  )
}

function ToolbarSep() {
  return <div className="w-px h-5 bg-nx-border mx-1" />
}

export function Toolbar() {
  return (
    <div className="flex items-center h-[38px] bg-nx-bg border-b border-nx-border shrink-0 px-2 gap-0.5">
      <ToolbarButton icon={<FolderOpen size={14} />} label="Open Project" />
      <ToolbarSep />
      <ToolbarButton icon={<CheckSquare size={14} />} label="Validate All" />
      <ToolbarButton
        icon={<Play size={14} />}
        label="Run Simulation"
        variant="primary"
      />
      <ToolbarButton
        icon={<Square size={14} />}
        label="Stop"
        variant="danger"
        disabled
      />
      <ToolbarButton icon={<RefreshCw size={14} />} label="Reset" disabled />
      <ToolbarSep />

      <div className="flex items-center gap-1.5 px-2.5 h-7 rounded border border-nx-border text-xs text-nx-text-2 hover:text-nx-text hover:border-nx-muted transition-colors cursor-pointer select-none">
        <Cpu size={13} />
        <span>ESP32 DevKit V1</span>
        <ChevronDown size={12} className="ml-1 opacity-60" />
      </div>

      <ToolbarSep />
      <ToolbarButton icon={<GitBranch size={14} />} label="main" />

      <div className="ml-auto flex items-center gap-2 pr-1">
        <div className="flex items-center gap-1.5 text-2xs text-nx-muted">
          <span className="w-1.5 h-1.5 rounded-full bg-nx-success animate-pulse" />
          Daemon Ready
        </div>
        <div className="flex items-center gap-1.5 text-2xs text-nx-muted">
          <span className="w-1.5 h-1.5 rounded-full bg-nx-success" />
          16 Engines
        </div>
      </div>
    </div>
  )
}
