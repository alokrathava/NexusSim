import { AlertCircle, Hammer, Terminal, Activity, FileText, GitBranch, X } from 'lucide-react'
import { clsx } from 'clsx'
import { useUIStore } from '@/stores/ui-store'
import type { BottomTab } from '@/types/ui'
import { ProblemsPanel } from '@/features/problems/ProblemsPanel'
import { GitPanel } from '@/features/git/GitPanel'

interface TabMeta {
  id: BottomTab
  label: string
  icon: React.ReactNode
}

const TABS: TabMeta[] = [
  { id: 'problems',       label: 'Problems',       icon: <AlertCircle size={13} /> },
  { id: 'build',          label: 'Build',          icon: <Hammer size={13} /> },
  { id: 'terminal',       label: 'Terminal',       icon: <Terminal size={13} /> },
  { id: 'runtime-events', label: 'Runtime Events', icon: <Activity size={13} /> },
  { id: 'daemon-logs',    label: 'Daemon Logs',    icon: <FileText size={13} /> },
  { id: 'git',            label: 'Git',            icon: <GitBranch size={13} /> },
]

function TerminalContent() {
  return (
    <div className="flex-1 bg-nx-bg font-mono text-xs text-nx-text-2 p-3 overflow-y-auto">
      <p className="text-nx-success">NexusSim daemon v0.1.0 — ready</p>
      <p className="text-nx-muted">Listening on 127.0.0.1:7878</p>
      <p className="text-nx-muted">Engines loaded: 16</p>
      <p className="text-nx-muted mt-2">$ _</p>
    </div>
  )
}

function DaemonLogsContent() {
  const lines = [
    { level: 'info',  text: 'ProjectEngine: loaded project "ESP32 Smart Distance Gate"' },
    { level: 'info',  text: 'ComponentRegistryEngine: 14 built-in components registered' },
    { level: 'info',  text: 'ElectricalEngine: topology validated, 2 warnings' },
    { level: 'warn',  text: 'ElectricalEngine: logic voltage mismatch on GPIO18 (5V→3.3V)' },
    { level: 'warn',  text: 'PhysicalLayoutEngine: battery placement above center zone' },
    { level: 'info',  text: 'DiagnosticsEngine: 3 problems collected' },
  ]
  const colors: Record<string, string> = { info: 'text-nx-info', warn: 'text-nx-warning', error: 'text-nx-error' }
  return (
    <div className="flex-1 bg-nx-bg font-mono text-xs overflow-y-auto p-3 space-y-0.5">
      {lines.map((l, i) => (
        <div key={i} className="flex gap-2">
          <span className={clsx('uppercase text-2xs shrink-0 mt-px', colors[l.level] ?? 'text-nx-muted')}>
            [{l.level}]
          </span>
          <span className="text-nx-text-2">{l.text}</span>
        </div>
      ))}
    </div>
  )
}

const CONTENT: Record<BottomTab, React.ReactNode> = {
  problems:         <ProblemsPanel />,
  build:            <div className="flex-1 font-mono text-xs text-nx-muted p-3">No build output. Run a build to see output here.</div>,
  terminal:         <TerminalContent />,
  'runtime-events': <div className="flex-1 font-mono text-xs text-nx-muted p-3">No runtime events. Start simulation to see events.</div>,
  'daemon-logs':    <DaemonLogsContent />,
  git:              <GitPanel />,
}

export function BottomPanel() {
  const { bottomPanelOpen, toggleBottomPanel, activeBottomTab, setActiveBottomTab } = useUIStore()

  if (!bottomPanelOpen) return null

  return (
    <div className={clsx('shrink-0 flex flex-col border-t border-nx-border bg-nx-panel overflow-hidden', activeBottomTab === 'git' ? 'h-[300px]' : 'h-[220px]')}>
      <div className="flex items-center bg-nx-bg-2 border-b border-nx-border shrink-0">
        {TABS.map((tab) => {
          const active = tab.id === activeBottomTab
          return (
            <button
              key={tab.id}
              onClick={() => setActiveBottomTab(tab.id)}
              className={clsx(
                'flex items-center gap-1.5 px-3 h-8 text-xs border-r border-nx-border transition-colors shrink-0 select-none',
                active ? 'text-nx-text bg-nx-panel' : 'text-nx-muted hover:text-nx-text-2 hover:bg-nx-panel-hov',
              )}
            >
              <span className={active ? 'text-nx-blue' : ''}>{tab.icon}</span>
              {tab.label}
            </button>
          )
        })}
        <button
          onClick={toggleBottomPanel}
          className="ml-auto mr-2 w-5 h-5 flex items-center justify-center rounded text-nx-muted hover:text-nx-text hover:bg-nx-panel-hov transition-colors"
        >
          <X size={12} />
        </button>
      </div>
      <div className="flex-1 flex flex-col overflow-hidden">
        {CONTENT[activeBottomTab]}
      </div>
    </div>
  )
}
