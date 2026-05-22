import { X, CircuitBoard, GitBranch, Layers, LayoutGrid, Zap, Code2, Play, Network, Activity } from 'lucide-react'
import { clsx } from 'clsx'
import { useUIStore } from '@/stores/ui-store'
import { useProjectStore } from '@/stores/project-store'
import { EmptyIdeState } from '@/features/welcome/EmptyIdeState'
import type { EditorTab } from '@/types/ui'
import { HardwareTopologyEditor } from '@/features/hardware-topology/HardwareTopologyEditor'
import { WiringDiagramEditor } from '@/features/wiring-diagram/WiringDiagramEditor'
import { SchematicEditor } from '@/features/schematic/SchematicEditor'
import { PowerAnalysisEditor } from '@/features/power-analysis/PowerAnalysisEditor'
import { PhysicalLayoutEditor } from '@/features/physical-layout/PhysicalLayoutEditor'
import { FirmwareEditor } from '@/features/firmware/FirmwareEditor'
import { RuntimeSimulationEditor } from '@/features/runtime-simulation/RuntimeSimulationEditor'
import { NetworkTopologyEditor } from '@/features/network-topology/NetworkTopologyEditor'

interface TabMeta {
  id: EditorTab
  label: string
  icon: React.ReactNode
}

const TABS: TabMeta[] = [
  { id: 'hardware-topology',  label: 'Hardware Topology',  icon: <CircuitBoard size={13} /> },
  { id: 'wiring-diagram',     label: 'Wiring Diagram',     icon: <GitBranch size={13} /> },
  { id: 'schematic',          label: 'Schematic',          icon: <Layers size={13} /> },
  { id: 'physical-layout',    label: 'Physical Layout',    icon: <LayoutGrid size={13} /> },
  { id: 'power-analysis',     label: 'Power Analysis',     icon: <Zap size={13} /> },
  { id: 'firmware',           label: 'Firmware',           icon: <Code2 size={13} /> },
  { id: 'runtime-simulation', label: 'Runtime Simulation', icon: <Play size={13} /> },
  { id: 'network-topology',   label: 'Network Topology',   icon: <Network size={13} /> },
  { id: 'diagnostics',        label: 'Diagnostics',        icon: <Activity size={13} /> },
]

const TAB_MAP = Object.fromEntries(TABS.map((t) => [t.id, t])) as Record<EditorTab, TabMeta>

function EditorTabBar() {
  const { openEditorTabs, activeEditorTab, setActiveEditorTab, closeEditorTab, openEditorTab } = useUIStore()

  return (
    <div className="flex items-end bg-nx-bg-2 border-b border-nx-border shrink-0 overflow-x-auto">
      {openEditorTabs.map((id) => {
        const meta = TAB_MAP[id]
        const active = id === activeEditorTab
        return (
          <div
            key={id}
            className={clsx(
              'flex items-center gap-1.5 px-3 h-8 shrink-0 border-r border-nx-border cursor-pointer select-none group',
              'text-xs transition-colors',
              active
                ? 'bg-nx-panel text-nx-text border-t-2 border-t-nx-blue'
                : 'text-nx-muted hover:text-nx-text-2 hover:bg-nx-panel-hov',
            )}
            onClick={() => setActiveEditorTab(id)}
          >
            <span className={clsx('shrink-0', active ? 'text-nx-blue' : 'text-nx-muted')}>
              {meta.icon}
            </span>
            <span>{meta.label}</span>
            <button
              className={clsx(
                'ml-1 w-3.5 h-3.5 rounded flex items-center justify-center opacity-0 group-hover:opacity-100 hover:bg-nx-border transition-opacity',
                active && 'opacity-60',
              )}
              onClick={(e) => { e.stopPropagation(); closeEditorTab(id) }}
            >
              <X size={10} />
            </button>
          </div>
        )
      })}

      <div className="flex items-center gap-1 px-2 ml-auto">
        {TABS.filter((t) => !openEditorTabs.includes(t.id)).map((t) => (
          <button
            key={t.id}
            title={`Open ${t.label}`}
            onClick={() => openEditorTab(t.id)}
            className="px-2 h-6 text-2xs text-nx-muted hover:text-nx-text-2 hover:bg-nx-panel-hov rounded transition-colors"
          >
            {t.label}
          </button>
        ))}
      </div>
    </div>
  )
}

function PlaceholderCanvas({ tab }: { tab: EditorTab }) {
  const meta = TAB_MAP[tab]
  return (
    <div className="flex-1 flex flex-col items-center justify-center bg-nx-bg text-nx-muted select-none overflow-hidden relative">
      <div className="absolute inset-0 opacity-[0.03]"
        style={{
          backgroundImage: 'radial-gradient(circle, #38BDF8 1px, transparent 1px)',
          backgroundSize: '24px 24px',
        }}
      />
      <div className="relative flex flex-col items-center gap-3">
        <span className="text-nx-border">{meta.icon}</span>
        <p className="text-sm font-medium text-nx-muted">{meta.label}</p>
        <p className="text-xs text-nx-border max-w-xs text-center">
          This view will be wired to the C++ daemon engine in a future task.
        </p>
      </div>
    </div>
  )
}

function EditorContent({ tab }: { tab: EditorTab }) {
  switch (tab) {
    case 'hardware-topology':  return <HardwareTopologyEditor />
    case 'wiring-diagram':     return <WiringDiagramEditor />
    case 'schematic':          return <SchematicEditor />
    case 'power-analysis':     return <PowerAnalysisEditor />
    case 'physical-layout':    return <PhysicalLayoutEditor />
    case 'firmware':           return <FirmwareEditor />
    case 'runtime-simulation': return <RuntimeSimulationEditor />
    case 'network-topology':   return <NetworkTopologyEditor />
    default:                   return <PlaceholderCanvas tab={tab} />
  }
}

export function EditorArea() {
  const { activeEditorTab, openEditorTabs } = useUIStore()
  const activeProjectPath = useProjectStore((s) => s.activeProjectPath)

  if (!activeProjectPath) {
    return <EmptyIdeState />
  }

  if (openEditorTabs.length === 0) {
    return (
      <div className="flex-1 flex flex-col items-center justify-center bg-nx-bg text-nx-muted">
        <p className="text-sm">No editor tabs open.</p>
        <p className="text-xs mt-1">Open a view from the toolbar or activity bar.</p>
      </div>
    )
  }

  return (
    <div className="flex-1 flex flex-col min-w-0 overflow-hidden">
      <EditorTabBar />
      <EditorContent tab={activeEditorTab} />
    </div>
  )
}
