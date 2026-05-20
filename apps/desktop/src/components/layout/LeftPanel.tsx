import { ChevronRight, ChevronDown, FolderOpen, File, Cpu, CircuitBoard } from 'lucide-react'
import { useState } from 'react'
import { useUIStore } from '@/stores/ui-store'

function PanelHeader({ title }: { title: string }) {
  return (
    <div className="flex items-center px-3 h-8 shrink-0 border-b border-nx-border">
      <span className="text-2xs font-semibold uppercase tracking-widest text-nx-muted">
        {title}
      </span>
    </div>
  )
}

interface TreeNode {
  label: string
  icon?: React.ReactNode
  children?: TreeNode[]
  type?: 'file' | 'folder'
}

const PROJECT_TREE: TreeNode[] = [
  {
    label: 'ESP32 Smart Distance Gate',
    icon: <FolderOpen size={13} className="text-nx-blue" />,
    type: 'folder',
    children: [
      {
        label: 'Hardware',
        icon: <FolderOpen size={13} className="text-nx-text-2" />,
        type: 'folder',
        children: [
          { label: 'hardware-graph.json', icon: <CircuitBoard size={13} className="text-nx-info" />, type: 'file' },
          { label: 'physical-layout.json', icon: <File size={13} className="text-nx-text-2" />, type: 'file' },
        ],
      },
      {
        label: 'Firmware',
        icon: <FolderOpen size={13} className="text-nx-text-2" />,
        type: 'folder',
        children: [
          { label: 'main.cpp', icon: <File size={13} className="text-nx-warning" />, type: 'file' },
          { label: 'platformio.ini', icon: <File size={13} className="text-nx-text-2" />, type: 'file' },
        ],
      },
      { label: 'nexus.project.json', icon: <File size={13} className="text-nx-success" />, type: 'file' },
    ],
  },
]

function TreeItem({ node, depth = 0 }: { node: TreeNode; depth?: number }) {
  const [expanded, setExpanded] = useState(depth < 1)
  const hasChildren = (node.children?.length ?? 0) > 0

  return (
    <div>
      <div
        className="flex items-center gap-1 h-6 px-2 text-xs text-nx-text-2 hover:bg-nx-panel-hov hover:text-nx-text cursor-pointer select-none transition-colors"
        style={{ paddingLeft: `${8 + depth * 12}px` }}
        onClick={() => hasChildren && setExpanded(!expanded)}
      >
        {hasChildren ? (
          expanded ? <ChevronDown size={12} className="shrink-0 text-nx-muted" /> : <ChevronRight size={12} className="shrink-0 text-nx-muted" />
        ) : (
          <span className="w-3" />
        )}
        <span className="w-3.5 h-3.5 shrink-0 flex items-center justify-center">{node.icon}</span>
        <span className="truncate">{node.label}</span>
      </div>
      {expanded && node.children?.map((child, i) => (
        <TreeItem key={i} node={child} depth={depth + 1} />
      ))}
    </div>
  )
}

function ProjectPanel() {
  return (
    <div className="flex flex-col h-full overflow-hidden">
      <PanelHeader title="Project" />
      <div className="flex-1 overflow-y-auto py-1">
        {PROJECT_TREE.map((node, i) => (
          <TreeItem key={i} node={node} />
        ))}
      </div>
    </div>
  )
}

function ComponentsPanel() {
  const categories = [
    { label: 'Boards', items: ['ESP32 DevKit', 'Arduino Uno', 'Raspberry Pi 4'] },
    { label: 'Sensors', items: ['HC-SR04 Ultrasonic', 'DHT22 Temp/Humidity', 'MPU-6050 IMU'] },
    { label: 'Actuators', items: ['SG90 Servo', 'DC Motor', 'Stepper Motor'] },
    { label: 'Power', items: ['Li-Ion Battery', 'Buck Converter', 'BMS Module'] },
    { label: 'I/O', items: ['LED Generic', 'Button', 'Buzzer'] },
  ]

  return (
    <div className="flex flex-col h-full overflow-hidden">
      <PanelHeader title="Component Library" />
      <div className="px-2 py-1.5 border-b border-nx-border">
        <input
          type="text"
          placeholder="Search components…"
          className="w-full bg-nx-panel border border-nx-border rounded px-2 py-1 text-xs text-nx-text placeholder-nx-muted focus:outline-none focus:border-nx-blue"
        />
      </div>
      <div className="flex-1 overflow-y-auto py-1">
        {categories.map((cat) => (
          <div key={cat.label}>
            <div className="px-3 py-1.5 text-2xs font-semibold uppercase tracking-widest text-nx-muted">
              {cat.label}
            </div>
            {cat.items.map((item) => (
              <div
                key={item}
                className="flex items-center gap-2 px-3 h-6 text-xs text-nx-text-2 hover:bg-nx-panel-hov hover:text-nx-text cursor-pointer select-none"
              >
                <Cpu size={12} className="text-nx-muted shrink-0" />
                {item}
              </div>
            ))}
          </div>
        ))}
      </div>
    </div>
  )
}

const PANEL_CONTENT: Record<string, React.ReactNode> = {
  project:    <ProjectPanel />,
  components: <ComponentsPanel />,
  hardware:   <div className="p-3 text-xs text-nx-muted">Hardware Graph Explorer</div>,
  firmware:   <div className="p-3 text-xs text-nx-muted">Firmware Bindings</div>,
  runtime:    <div className="p-3 text-xs text-nx-muted">Runtime Controls</div>,
  network:    <div className="p-3 text-xs text-nx-muted">Network Topology</div>,
  problems:   <div className="p-3 text-xs text-nx-muted">Problems</div>,
  plugins:    <div className="p-3 text-xs text-nx-muted">Installed Plugins</div>,
  mcp:        <div className="p-3 text-xs text-nx-muted">MCP / AI Agent</div>,
  settings:   <div className="p-3 text-xs text-nx-muted">Settings</div>,
}

export function LeftPanel() {
  const { leftPanelOpen, activeActivity } = useUIStore()

  if (!leftPanelOpen) return null

  return (
    <div className="w-[260px] shrink-0 flex flex-col bg-nx-panel border-r border-nx-border overflow-hidden">
      {PANEL_CONTENT[activeActivity] ?? (
        <div className="p-3 text-xs text-nx-muted">{activeActivity}</div>
      )}
    </div>
  )
}
