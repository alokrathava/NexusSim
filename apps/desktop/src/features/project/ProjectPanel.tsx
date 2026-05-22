import { useState, useEffect, useRef, useCallback } from 'react'
import {
  ChevronRight, ChevronDown,
  FolderOpen, Folder,
  FileJson2, FileCode2,
  CircuitBoard, Layers, Code2, Play, Network, AlertTriangle,
  Cpu, Puzzle, Settings2,
  Plus, Terminal, CheckCircle2, MoreHorizontal,
  AlertCircle,
} from 'lucide-react'
import { clsx } from 'clsx'
import { useProjectStore } from '@/stores/project-store'
import { useUIStore } from '@/stores/ui-store'
import type { EditorTab } from '@/types/ui'

// ── Tree node model ───────────────────────────────────────────────────────────

type ValidationStatus = 'ok' | 'warning' | 'error' | 'unknown'

interface TreeNode {
  id: string
  label: string
  icon: React.ReactNode
  type: 'file' | 'folder'
  children?: TreeNode[]
  editorTab?: EditorTab
  engine?: string
  problemCount?: number
  validationStatus?: ValidationStatus
}

// ── Static project tree ───────────────────────────────────────────────────────

const iconClass = 'shrink-0'

function buildProjectTree(projectName: string): TreeNode[] {
  return [
    {
      id: 'root',
      label: projectName,
      icon: <FolderOpen size={13} className={clsx(iconClass, 'text-nx-blue')} />,
      type: 'folder',
      problemCount: 2,
      validationStatus: 'warning',
      children: [
        {
          id: 'hardware',
          label: 'hardware',
          icon: <Folder size={13} className={clsx(iconClass, 'text-nx-text-2')} />,
          type: 'folder',
          engine: 'HardwareGraphEngine',
          problemCount: 1,
          validationStatus: 'warning',
          children: [
            {
              id: 'topology.json',
              label: 'topology.json',
              icon: <CircuitBoard size={13} className={clsx(iconClass, 'text-nx-info')} />,
              type: 'file',
              editorTab: 'hardware-topology',
              engine: 'HardwareGraphEngine',
              validationStatus: 'ok',
            },
            {
              id: 'schematic.json',
              label: 'schematic.json',
              icon: <CircuitBoard size={13} className={clsx(iconClass, 'text-nx-info')} />,
              type: 'file',
              editorTab: 'schematic',
              engine: 'ElectricalEngine',
              problemCount: 1,
              validationStatus: 'warning',
            },
          ],
        },
        {
          id: 'physical',
          label: 'physical',
          icon: <Folder size={13} className={clsx(iconClass, 'text-nx-text-2')} />,
          type: 'folder',
          engine: 'PhysicalLayoutEngine',
          validationStatus: 'ok',
          children: [
            {
              id: 'physical-layout.json',
              label: 'physical-layout.json',
              icon: <Layers size={13} className={clsx(iconClass, 'text-nx-text-2')} />,
              type: 'file',
              editorTab: 'physical-layout',
              engine: 'PhysicalLayoutEngine',
              validationStatus: 'ok',
            },
          ],
        },
        {
          id: 'firmware',
          label: 'firmware',
          icon: <Folder size={13} className={clsx(iconClass, 'text-nx-text-2')} />,
          type: 'folder',
          engine: 'FirmwareEngine',
          validationStatus: 'unknown',
          children: [
            {
              id: 'esp32-main',
              label: 'esp32-main',
              icon: <FolderOpen size={13} className={clsx(iconClass, 'text-nx-text-2')} />,
              type: 'folder',
              validationStatus: 'unknown',
              children: [
                {
                  id: 'platformio.ini',
                  label: 'platformio.ini',
                  icon: <Settings2 size={13} className={clsx(iconClass, 'text-nx-muted')} />,
                  type: 'file',
                  editorTab: 'firmware',
                  validationStatus: 'unknown',
                },
                {
                  id: 'src',
                  label: 'src',
                  icon: <Folder size={13} className={clsx(iconClass, 'text-nx-text-2')} />,
                  type: 'folder',
                  children: [
                    {
                      id: 'main.cpp',
                      label: 'main.cpp',
                      icon: <FileCode2 size={13} className={clsx(iconClass, 'text-nx-warning')} />,
                      type: 'file',
                      editorTab: 'firmware',
                      validationStatus: 'unknown',
                    },
                  ],
                },
              ],
            },
          ],
        },
        {
          id: 'simulation',
          label: 'simulation',
          icon: <Folder size={13} className={clsx(iconClass, 'text-nx-text-2')} />,
          type: 'folder',
          problemCount: 2,
          validationStatus: 'warning',
          children: [
            {
              id: 'runtime.json',
              label: 'runtime.json',
              icon: <Play size={13} className={clsx(iconClass, 'text-nx-success')} />,
              type: 'file',
              editorTab: 'runtime-simulation',
              engine: 'SimulationRuntimeEngine',
              validationStatus: 'ok',
            },
            {
              id: 'network.json',
              label: 'network.json',
              icon: <Network size={13} className={clsx(iconClass, 'text-nx-info')} />,
              type: 'file',
              editorTab: 'network-topology',
              engine: 'NetworkEngine',
              validationStatus: 'ok',
            },
            {
              id: 'diagnostics.json',
              label: 'diagnostics.json',
              icon: <AlertTriangle size={13} className={clsx(iconClass, 'text-nx-warning')} />,
              type: 'file',
              editorTab: 'diagnostics',
              engine: 'DiagnosticsEngine',
              problemCount: 2,
              validationStatus: 'warning',
            },
          ],
        },
        {
          id: 'components',
          label: 'components',
          icon: <Folder size={13} className={clsx(iconClass, 'text-nx-text-2')} />,
          type: 'folder',
          validationStatus: 'ok',
          children: [
            {
              id: 'local-components.json',
              label: 'local-components.json',
              icon: <Cpu size={13} className={clsx(iconClass, 'text-nx-info')} />,
              type: 'file',
              validationStatus: 'ok',
            },
          ],
        },
        {
          id: 'plugins',
          label: 'plugins',
          icon: <Folder size={13} className={clsx(iconClass, 'text-nx-text-2')} />,
          type: 'folder',
          validationStatus: 'unknown',
          children: [
            {
              id: 'enabled-plugins.json',
              label: 'enabled-plugins.json',
              icon: <Puzzle size={13} className={clsx(iconClass, 'text-nx-text-2')} />,
              type: 'file',
              validationStatus: 'unknown',
            },
          ],
        },
        {
          id: 'assets',
          label: 'assets',
          icon: <Folder size={13} className={clsx(iconClass, 'text-nx-text-2')} />,
          type: 'folder',
          validationStatus: 'unknown',
        },
        {
          id: 'nexus.project.json',
          label: 'nexus.project.json',
          icon: <FileJson2 size={13} className={clsx(iconClass, 'text-nx-success')} />,
          type: 'file',
          engine: 'ProjectEngine',
          validationStatus: 'ok',
        },
      ],
    },
  ]
}

// ── Status badge ──────────────────────────────────────────────────────────────

function StatusBadge({ status, count }: { status?: ValidationStatus; count?: number }) {
  if (count && count > 0) {
    const color =
      status === 'error' ? 'text-nx-error' :
      status === 'warning' ? 'text-nx-warning' :
      'text-nx-muted'
    return (
      <span className={clsx('text-2xs font-medium shrink-0 ml-auto', color)}>
        {count}
      </span>
    )
  }
  if (status === 'error') {
    return <AlertCircle size={10} className="shrink-0 ml-auto text-nx-error" />
  }
  if (status === 'warning') {
    return <AlertTriangle size={10} className="shrink-0 ml-auto text-nx-warning" />
  }
  if (status === 'ok') {
    return <CheckCircle2 size={10} className="shrink-0 ml-auto text-nx-success opacity-60" />
  }
  return null
}

// ── Context menu ──────────────────────────────────────────────────────────────

interface ContextMenuState {
  x: number
  y: number
  node: TreeNode
}

interface ContextMenuProps {
  state: ContextMenuState
  onClose: () => void
}

const CONTEXT_ITEMS = [
  { id: 'new-component',    icon: <Cpu size={12} />,         label: 'New Component' },
  { id: 'new-firmware',     icon: <Code2 size={12} />,       label: 'New Firmware Target' },
  null,
  { id: 'open-explorer',   icon: <FolderOpen size={12} />,  label: 'Open in File Explorer' },
  { id: 'reveal-terminal', icon: <Terminal size={12} />,    label: 'Reveal in Terminal' },
  null,
  { id: 'validate',        icon: <CheckCircle2 size={12} />,label: 'Validate File' },
  { id: 'view-json',       icon: <FileJson2 size={12} />,   label: 'View JSON' },
] as const

function ContextMenu({ state, onClose }: ContextMenuProps) {
  const ref = useRef<HTMLDivElement>(null)

  useEffect(() => {
    function handle(e: MouseEvent) {
      if (ref.current && !ref.current.contains(e.target as Node)) onClose()
    }
    document.addEventListener('mousedown', handle)
    return () => document.removeEventListener('mousedown', handle)
  }, [onClose])

  return (
    <div
      ref={ref}
      className="fixed z-50 bg-nx-panel border border-nx-border rounded shadow-lg py-1 min-w-[180px]"
      style={{ left: state.x, top: state.y }}
    >
      {CONTEXT_ITEMS.map((item, i) =>
        item === null ? (
          <div key={i} className="my-1 h-px bg-nx-border mx-2" />
        ) : (
          <button
            key={item.id}
            className="flex items-center gap-2 w-full px-3 h-7 text-xs text-nx-text-2 hover:bg-nx-panel-hov hover:text-nx-text transition-colors"
            onClick={() => { onClose() }}
          >
            <span className="text-nx-muted">{item.icon}</span>
            {item.label}
          </button>
        )
      )}
      <div className="my-1 h-px bg-nx-border mx-2" />
      <div className="px-3 pt-1 pb-1 text-2xs text-nx-muted truncate max-w-[200px]">
        {state.node.engine ? `Engine: ${state.node.engine}` : state.node.label}
      </div>
    </div>
  )
}

// ── Tree item ─────────────────────────────────────────────────────────────────

interface TreeItemProps {
  node: TreeNode
  depth: number
  onContextMenu: (e: React.MouseEvent, node: TreeNode) => void
  onFileClick: (node: TreeNode) => void
}

function TreeItem({ node, depth, onContextMenu, onFileClick }: TreeItemProps) {
  const hasChildren = (node.children?.length ?? 0) > 0
  const [expanded, setExpanded] = useState(depth < 1)
  const [hovered, setHovered] = useState(false)

  function handleClick() {
    if (hasChildren) {
      setExpanded((v) => !v)
    } else if (node.type === 'file') {
      onFileClick(node)
    }
  }

  return (
    <div>
      <div
        className="flex items-center h-[22px] pr-2 text-xs text-nx-text-2 hover:bg-nx-panel-hov hover:text-nx-text cursor-pointer select-none transition-colors group"
        style={{ paddingLeft: `${6 + depth * 12}px` }}
        onClick={handleClick}
        onContextMenu={(e) => { e.preventDefault(); onContextMenu(e, node) }}
        onMouseEnter={() => setHovered(true)}
        onMouseLeave={() => setHovered(false)}
      >
        {/* Expand/collapse chevron */}
        <span className="w-4 shrink-0 flex items-center justify-center">
          {hasChildren ? (
            expanded
              ? <ChevronDown size={11} className="text-nx-muted" />
              : <ChevronRight size={11} className="text-nx-muted" />
          ) : null}
        </span>

        {/* File/folder icon */}
        <span className="mr-1.5">{node.icon}</span>

        {/* Label */}
        <span className="truncate flex-1 leading-none">{node.label}</span>

        {/* Context menu trigger on hover */}
        {hovered && (
          <button
            className="ml-1 shrink-0 text-nx-muted hover:text-nx-text-2 opacity-70"
            onClick={(e) => { e.stopPropagation(); onContextMenu(e, node) }}
          >
            <MoreHorizontal size={11} />
          </button>
        )}

        {/* Status badge */}
        {!hovered && (
          <StatusBadge
            status={node.validationStatus}
            count={node.problemCount}
          />
        )}
      </div>

      {expanded && node.children?.map((child) => (
        <TreeItem
          key={child.id}
          node={child}
          depth={depth + 1}
          onContextMenu={onContextMenu}
          onFileClick={onFileClick}
        />
      ))}
    </div>
  )
}

// ── Panel header ──────────────────────────────────────────────────────────────

function PanelHeader({ title, actions }: { title: string; actions?: React.ReactNode }) {
  return (
    <div className="flex items-center justify-between px-3 h-8 shrink-0 border-b border-nx-border">
      <span className="text-2xs font-semibold uppercase tracking-widest text-nx-muted">
        {title}
      </span>
      {actions}
    </div>
  )
}

// ── ProjectPanel ──────────────────────────────────────────────────────────────

export function ProjectPanel() {
  const activeProjectName = useProjectStore((s) => s.activeProjectName)
  const activeProjectPath = useProjectStore((s) => s.activeProjectPath)
  const openEditorTab = useUIStore((s) => s.openEditorTab)
  const setNewProjectWizardOpen = useUIStore((s) => s.setNewProjectWizardOpen)
  const [contextMenu, setContextMenu] = useState<ContextMenuState | null>(null)

  if (!activeProjectPath) {
    return (
      <div className="flex flex-col h-full overflow-hidden">
        <PanelHeader title="Project" />
        <div className="flex-1 flex flex-col items-center justify-center px-4 text-center gap-3">
          <FolderOpen size={24} className="text-nx-muted" />
          <div>
            <p className="text-xs text-nx-muted font-medium">No project open</p>
            <p className="text-2xs text-nx-muted mt-0.5">Create or open a project to see files here.</p>
          </div>
          <button
            onClick={() => setNewProjectWizardOpen(true)}
            className="px-3 py-1.5 text-2xs text-nx-blue border border-nx-blue/30 rounded hover:bg-nx-blue/10 transition-colors"
          >
            New Project
          </button>
        </div>
      </div>
    )
  }

  const projectName = activeProjectName ?? 'Project'
  const tree = buildProjectTree(projectName)

  const handleContextMenu = useCallback((e: React.MouseEvent, node: TreeNode) => {
    e.preventDefault()
    const rect = { x: e.clientX + 2, y: e.clientY }
    setContextMenu({ x: rect.x, y: rect.y, node })
  }, [])

  const handleFileClick = useCallback((node: TreeNode) => {
    if (node.editorTab) openEditorTab(node.editorTab)
  }, [openEditorTab])

  return (
    <div className="flex flex-col h-full overflow-hidden">
      <PanelHeader
        title="Project"
        actions={
          <button
            className="text-nx-muted hover:text-nx-text-2 transition-colors"
            title="New file or folder"
          >
            <Plus size={13} />
          </button>
        }
      />

      <div className="flex-1 overflow-y-auto py-0.5">
        {tree.map((node) => (
          <TreeItem
            key={node.id}
            node={node}
            depth={0}
            onContextMenu={handleContextMenu}
            onFileClick={handleFileClick}
          />
        ))}
      </div>

      {contextMenu && (
        <ContextMenu
          state={contextMenu}
          onClose={() => setContextMenu(null)}
        />
      )}
    </div>
  )
}
