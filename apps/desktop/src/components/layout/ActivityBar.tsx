import {
  FolderOpen, Cpu, CircuitBoard, Code2, Play, Network,
  AlertTriangle, Puzzle, Bot, Settings,
} from 'lucide-react'
import { clsx } from 'clsx'
import { useUIStore } from '@/stores/ui-store'
import type { ActivityItem } from '@/types/ui'

interface ActivityEntry {
  id: ActivityItem
  icon: React.ReactNode
  label: string
}

const TOP_ITEMS: ActivityEntry[] = [
  { id: 'project',    icon: <FolderOpen size={20} />,    label: 'Project Explorer' },
  { id: 'components', icon: <Cpu size={20} />,           label: 'Component Library' },
  { id: 'hardware',   icon: <CircuitBoard size={20} />,  label: 'Hardware Graph' },
  { id: 'firmware',   icon: <Code2 size={20} />,         label: 'Firmware' },
  { id: 'runtime',    icon: <Play size={20} />,          label: 'Runtime Simulation' },
  { id: 'network',    icon: <Network size={20} />,       label: 'Network Topology' },
  { id: 'problems',   icon: <AlertTriangle size={20} />, label: 'Problems' },
  { id: 'plugins',    icon: <Puzzle size={20} />,        label: 'Plugins' },
  { id: 'mcp',        icon: <Bot size={20} />,           label: 'MCP / AI Agent' },
]

const BOTTOM_ITEMS: ActivityEntry[] = [
  { id: 'settings', icon: <Settings size={20} />, label: 'Settings' },
]

interface ActivityButtonProps {
  entry: ActivityEntry
  active: boolean
  badge?: number
  onClick: () => void
}

function ActivityButton({ entry, active, badge, onClick }: ActivityButtonProps) {
  return (
    <button
      title={entry.label}
      onClick={onClick}
      className={clsx(
        'relative w-[48px] h-[48px] flex items-center justify-center',
        'transition-colors group',
        active
          ? 'text-nx-text'
          : 'text-nx-muted hover:text-nx-text-2',
      )}
    >
      {active && (
        <span className="absolute left-0 top-1/2 -translate-y-1/2 w-0.5 h-6 bg-nx-blue rounded-r" />
      )}
      {entry.icon}
      {badge != null && badge > 0 && (
        <span className="absolute top-2 right-2 min-w-[16px] h-4 px-1 rounded-full bg-nx-error text-white text-2xs flex items-center justify-center font-medium leading-none">
          {badge > 99 ? '99+' : badge}
        </span>
      )}
      <span className="sr-only">{entry.label}</span>
    </button>
  )
}

export function ActivityBar() {
  const { activeActivity, setActiveActivity, settingsOpen, toggleSettings } = useUIStore()
  const diagnosticCounts = useUIStore((s) => s.diagnosticCounts)

  const problemsBadge = diagnosticCounts
    ? (diagnosticCounts.fatal + diagnosticCounts.errors + diagnosticCounts.warnings)
    : 0

  return (
    <div className="flex flex-col w-[48px] bg-nx-bg-2 border-r border-nx-border shrink-0 select-none">
      <div className="flex flex-col flex-1">
        {TOP_ITEMS.map((entry) => (
          <ActivityButton
            key={entry.id}
            entry={entry}
            active={activeActivity === entry.id}
            badge={entry.id === 'problems' ? problemsBadge : undefined}
            onClick={() => setActiveActivity(entry.id)}
          />
        ))}
      </div>
      <div className="flex flex-col">
        {BOTTOM_ITEMS.map((entry) => (
          <ActivityButton
            key={entry.id}
            entry={entry}
            active={settingsOpen}
            onClick={toggleSettings}
          />
        ))}
      </div>
    </div>
  )
}
