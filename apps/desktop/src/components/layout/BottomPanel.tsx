import { AlertCircle, Hammer, Terminal, Activity, FileText, GitBranch, X } from 'lucide-react'
import { clsx } from 'clsx'
import { useUIStore } from '@/stores/ui-store'
import type { BottomTab } from '@/types/ui'

interface TabMeta {
  id: BottomTab
  label: string
  icon: React.ReactNode
  badge?: number
}

const TABS: TabMeta[] = [
  { id: 'problems',       label: 'Problems',       icon: <AlertCircle size={13} />, badge: 3 },
  { id: 'build',          label: 'Build',          icon: <Hammer size={13} /> },
  { id: 'terminal',       label: 'Terminal',       icon: <Terminal size={13} /> },
  { id: 'runtime-events', label: 'Runtime Events', icon: <Activity size={13} /> },
  { id: 'daemon-logs',    label: 'Daemon Logs',    icon: <FileText size={13} /> },
  { id: 'git',            label: 'Git',            icon: <GitBranch size={13} /> },
]

interface ProblemEntry {
  severity: 'error' | 'warning' | 'info'
  category: string
  message: string
  detail: string
  component: string
}

const SAMPLE_PROBLEMS: ProblemEntry[] = [
  {
    severity: 'warning',
    category: 'electrical',
    message: 'HC-SR04 ECHO outputs 5V but ESP32 GPIO 18 is 3.3V tolerant.',
    detail: 'Direct connection may damage the ESP32 input pin.',
    component: 'hcsr04_1 → esp32_1 [GPIO18]',
  },
  {
    severity: 'warning',
    category: 'physical',
    message: 'Battery placed in upper zone — recommended position is bottom/base layer.',
    detail: 'High center of gravity increases tip-over risk.',
    component: 'battery_1',
  },
  {
    severity: 'info',
    category: 'power',
    message: 'Servo SG90 powered from ESP32 3.3V rail.',
    detail: 'SG90 recommends 4.8–6V supply. Use dedicated power rail.',
    component: 'servo_1 → esp32_1 [3V3]',
  },
]

const SEVERITY_COLORS = {
  error:   'text-nx-error',
  warning: 'text-nx-warning',
  info:    'text-nx-info',
}

const SEVERITY_ICON = {
  error:   '●',
  warning: '▲',
  info:    '●',
}

function ProblemsContent() {
  return (
    <div className="flex flex-col h-full overflow-hidden">
      <div className="flex items-center gap-2 px-3 py-1.5 border-b border-nx-border shrink-0">
        <span className="text-xs text-nx-error font-medium flex items-center gap-1">
          <AlertCircle size={12} /> 0 errors
        </span>
        <span className="text-nx-border">|</span>
        <span className="text-xs text-nx-warning font-medium">▲ 2 warnings</span>
        <span className="text-nx-border">|</span>
        <span className="text-xs text-nx-info font-medium">● 1 info</span>
      </div>
      <div className="flex-1 overflow-y-auto">
        {SAMPLE_PROBLEMS.map((p, i) => (
          <div
            key={i}
            className="flex gap-3 px-3 py-2 border-b border-nx-border/50 hover:bg-nx-panel-hov cursor-pointer group"
          >
            <span className={clsx('shrink-0 mt-0.5 text-xs', SEVERITY_COLORS[p.severity])}>
              {SEVERITY_ICON[p.severity]}
            </span>
            <div className="flex-1 min-w-0">
              <p className="text-xs text-nx-text leading-snug">{p.message}</p>
              <p className="text-2xs text-nx-muted mt-0.5 leading-snug">{p.detail}</p>
              <p className="text-2xs text-nx-blue/80 mt-0.5 font-mono">{p.component}</p>
            </div>
            <span className="shrink-0 text-2xs text-nx-border uppercase tracking-wide mt-0.5">
              {p.category}
            </span>
          </div>
        ))}
      </div>
    </div>
  )
}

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
  problems:       <ProblemsContent />,
  build:          <div className="flex-1 font-mono text-xs text-nx-muted p-3">No build output. Run a build to see output here.</div>,
  terminal:       <TerminalContent />,
  'runtime-events': <div className="flex-1 font-mono text-xs text-nx-muted p-3">No runtime events. Start simulation to see events.</div>,
  'daemon-logs':  <DaemonLogsContent />,
  git:            <div className="flex-1 text-xs text-nx-muted p-3">Git status placeholder.</div>,
}

export function BottomPanel() {
  const { bottomPanelOpen, toggleBottomPanel, activeBottomTab, setActiveBottomTab } = useUIStore()

  if (!bottomPanelOpen) return null

  return (
    <div className="h-[220px] shrink-0 flex flex-col border-t border-nx-border bg-nx-panel overflow-hidden">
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
              {tab.badge != null && tab.badge > 0 && (
                <span className="ml-0.5 min-w-[16px] h-4 px-1 rounded-full bg-nx-warning/20 text-nx-warning text-2xs flex items-center justify-center">
                  {tab.badge}
                </span>
              )}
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
