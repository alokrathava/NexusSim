import { ChevronRight } from 'lucide-react'
import { useUIStore } from '@/stores/ui-store'
import { ProjectPanel } from '@/features/project/ProjectPanel'
import { ComponentLibraryPanel } from '@/features/component-library/ComponentLibraryPanel'
import { NetworkTopologyPanel } from '@/features/network-topology/NetworkTopologyPanel'
import { PluginManagerPanel } from '@/features/plugins/PluginManagerPanel'
import { McpPanel } from '@/features/mcp/McpPanel'
import { ProblemsPanel } from '@/features/problems/ProblemsPanel'
import type { EditorTab } from '@/types/ui'

// ── Quick-link panels ──────────────────────────────────────────────────────

interface QuickLinkItem {
  label: string
  tab: EditorTab
  description: string
}

interface QuickLinkPanelProps {
  title: string
  items: QuickLinkItem[]
}

function QuickLinkPanel({ title, items }: QuickLinkPanelProps) {
  const openEditorTab = useUIStore((s) => s.openEditorTab)
  return (
    <div className="p-3 space-y-1">
      <p className="text-[10px] font-semibold text-nx-muted uppercase tracking-widest mb-2 px-1">
        {title}
      </p>
      {items.map(({ label, tab, description }) => (
        <button
          key={tab}
          onClick={() => openEditorTab(tab)}
          className="w-full flex items-center gap-2 px-2 py-2 rounded text-left hover:bg-nx-panel-hov transition-colors group"
        >
          <div className="flex flex-col flex-1 min-w-0">
            <span className="text-xs text-nx-text-2 group-hover:text-nx-text">{label}</span>
            <span className="text-[10px] text-nx-muted leading-snug">{description}</span>
          </div>
          <ChevronRight size={11} className="shrink-0 text-nx-muted opacity-0 group-hover:opacity-60" />
        </button>
      ))}
    </div>
  )
}

// ── Panel content per activity ─────────────────────────────────────────────

const HARDWARE_LINKS: QuickLinkItem[] = [
  { label: 'Hardware Topology',  tab: 'hardware-topology', description: 'Component graph and net connections' },
  { label: 'Wiring Diagram',     tab: 'wiring-diagram',    description: 'Net-grouped wiring table' },
  { label: 'Schematic',          tab: 'schematic',         description: 'Electrical schematic view' },
  { label: 'Physical Layout',    tab: 'physical-layout',   description: '2D component arrangement' },
]

const FIRMWARE_LINKS: QuickLinkItem[] = [
  { label: 'Firmware Editor',   tab: 'firmware',    description: 'Source code, targets, and gutter markers' },
  { label: 'Power Analysis',    tab: 'power-analysis', description: 'Rail gauges, current, and runtime estimate' },
]

const RUNTIME_LINKS: QuickLinkItem[] = [
  { label: 'Runtime Simulation', tab: 'runtime-simulation', description: 'Virtual component state and sensor injection' },
  { label: 'Network Topology',   tab: 'network-topology',   description: 'Virtual networks and path resolution' },
]

function PanelContent({ activity }: { activity: string }) {
  switch (activity) {
    case 'project':    return <ProjectPanel />
    case 'components': return <ComponentLibraryPanel />
    case 'hardware':   return <QuickLinkPanel title="Hardware Views" items={HARDWARE_LINKS} />
    case 'firmware':   return <QuickLinkPanel title="Firmware" items={FIRMWARE_LINKS} />
    case 'runtime':    return <QuickLinkPanel title="Runtime Simulation" items={RUNTIME_LINKS} />
    case 'network':    return <NetworkTopologyPanel />
    case 'problems':   return <ProblemsPanel />
    case 'plugins':    return <PluginManagerPanel />
    case 'mcp':        return <McpPanel />
    default:           return <div className="p-3 text-xs text-nx-muted">{activity}</div>
  }
}

export function LeftPanel() {
  const leftPanelOpen = useUIStore((s) => s.leftPanelOpen)
  const activeActivity = useUIStore((s) => s.activeActivity)

  if (!leftPanelOpen) return null

  return (
    <div className="w-[260px] shrink-0 flex flex-col bg-nx-panel border-r border-nx-border overflow-hidden">
      <PanelContent activity={activeActivity} />
    </div>
  )
}
