import { useState, useEffect, useRef, useCallback } from 'react'
import {
  ChevronRight, ChevronDown,
  FolderOpen, Folder, File,
  FileJson2, FileCode2,
  CircuitBoard, Layers, Code2, Play, Network, AlertTriangle,
  Cpu, Puzzle, Settings2,
  Plus, Terminal, CheckCircle2, MoreHorizontal,
  AlertCircle, Loader2,
} from 'lucide-react'
import { clsx } from 'clsx'
import { useProjectStore } from '@/stores/project-store'
import { useUIStore } from '@/stores/ui-store'
import type { EditorTab } from '@/types/ui'
import { readProjectTree, type FsNode } from '@/services/tauriNative'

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

// ── Filesystem tree mapper ────────────────────────────────────────────────────

const iconClass = 'shrink-0'

const DIR_ENGINE_MAP: Record<string, string> = {
  hardware: 'HardwareGraphEngine',
  physical: 'PhysicalLayoutEngine',
  firmware: 'FirmwareEngine',
  simulation: 'SimulationRuntimeEngine',
}

interface KnownFileSpec {
  icon: React.ReactNode
  engine?: string
  editorTab?: EditorTab
}

const KNOWN_FILES: Record<string, KnownFileSpec> = {
  'nexus.project.json': {
    icon: <FileJson2 size={13} className={clsx(iconClass, 'text-nx-success')} />,
    engine: 'ProjectEngine',
  },
  'topology.json': {
    icon: <CircuitBoard size={13} className={clsx(iconClass, 'text-nx-info')} />,
    engine: 'HardwareGraphEngine',
    editorTab: 'hardware-topology',
  },
  'schematic.json': {
    icon: <CircuitBoard size={13} className={clsx(iconClass, 'text-nx-info')} />,
    engine: 'ElectricalEngine',
    editorTab: 'schematic',
  },
  'physical-layout.json': {
    icon: <Layers size={13} className={clsx(iconClass, 'text-nx-text-2')} />,
    engine: 'PhysicalLayoutEngine',
    editorTab: 'physical-layout',
  },
  'runtime.json': {
    icon: <Play size={13} className={clsx(iconClass, 'text-nx-success')} />,
    engine: 'SimulationRuntimeEngine',
    editorTab: 'runtime-simulation',
  },
  'network.json': {
    icon: <Network size={13} className={clsx(iconClass, 'text-nx-info')} />,
    engine: 'NetworkEngine',
    editorTab: 'network-topology',
  },
  'diagnostics.json': {
    icon: <AlertTriangle size={13} className={clsx(iconClass, 'text-nx-warning')} />,
    engine: 'DiagnosticsEngine',
    editorTab: 'diagnostics',
  },
  'local-components.json': {
    icon: <Cpu size={13} className={clsx(iconClass, 'text-nx-info')} />,
  },
  'enabled-plugins.json': {
    icon: <Puzzle size={13} className={clsx(iconClass, 'text-nx-text-2')} />,
  },
  'platformio.ini': {
    icon: <Settings2 size={13} className={clsx(iconClass, 'text-nx-muted')} />,
    editorTab: 'firmware',
  },
  'cmakelists.txt': {
    icon: <Settings2 size={13} className={clsx(iconClass, 'text-nx-muted')} />,
    editorTab: 'firmware',
  },
}

const FIRMWARE_EXTS = new Set(['cpp', 'c', 'h', 'hpp', 'ino', 'py', 's'])

function fsNodeToTreeNode(node: FsNode, isRoot: boolean): TreeNode {
  const lower = node.name.toLowerCase()

  if (node.kind === 'dir') {
    return {
      id: node.relativePath,
      label: node.name,
      icon: isRoot
        ? <FolderOpen size={13} className={clsx(iconClass, 'text-nx-blue')} />
        : <Folder size={13} className={clsx(iconClass, 'text-nx-text-2')} />,
      type: 'folder',
      engine: DIR_ENGINE_MAP[lower],
      children: node.children.map((c) => fsNodeToTreeNode(c, false)),
    }
  }

  // Known NexusSim files by exact name
  const spec = KNOWN_FILES[lower]
  if (spec) {
    return {
      id: node.relativePath,
      label: node.name,
      icon: spec.icon,
      type: 'file',
      engine: spec.engine,
      editorTab: spec.editorTab,
    }
  }

  // Extension-based fallback
  const dotIdx = lower.lastIndexOf('.')
  const ext = dotIdx >= 0 ? lower.slice(dotIdx + 1) : ''

  if (FIRMWARE_EXTS.has(ext)) {
    return {
      id: node.relativePath,
      label: node.name,
      icon: <FileCode2 size={13} className={clsx(iconClass, 'text-nx-warning')} />,
      type: 'file',
      editorTab: 'firmware',
    }
  }

  if (ext === 'json') {
    return {
      id: node.relativePath,
      label: node.name,
      icon: <FileJson2 size={13} className={clsx(iconClass, 'text-nx-text-2')} />,
      type: 'file',
    }
  }

  return {
    id: node.relativePath,
    label: node.name,
    icon: <File size={13} className={clsx(iconClass, 'text-nx-muted')} />,
    type: 'file',
  }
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
  const [fsRoot, setFsRoot] = useState<FsNode | null>(null)
  const [treeLoading, setTreeLoading] = useState(false)
  const [treeError, setTreeError] = useState<string | null>(null)

  useEffect(() => {
    if (!activeProjectPath) {
      setFsRoot(null)
      setTreeError(null)
      return
    }
    setTreeLoading(true)
    setTreeError(null)
    readProjectTree(activeProjectPath)
      .then((root) => {
        if (!root) {
          setTreeError('Filesystem unavailable — open this project in the desktop app.')
        } else {
          setFsRoot(root)
        }
      })
      .catch((err: unknown) => {
        setTreeError(String(err))
      })
      .finally(() => {
        setTreeLoading(false)
      })
  }, [activeProjectPath])

  const handleContextMenu = useCallback((e: React.MouseEvent, node: TreeNode) => {
    e.preventDefault()
    setContextMenu({ x: e.clientX + 2, y: e.clientY, node })
  }, [])

  const handleFileClick = useCallback(
    (node: TreeNode) => {
      if (node.editorTab) openEditorTab(node.editorTab)
    },
    [openEditorTab],
  )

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

  const tree: TreeNode[] = fsRoot ? [fsNodeToTreeNode(fsRoot, true)] : []

  return (
    <div className="flex flex-col h-full overflow-hidden">
      <PanelHeader
        title={activeProjectName ?? 'Project'}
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
        {treeLoading && (
          <div className="flex items-center gap-2 px-4 py-3 text-xs text-nx-muted">
            <Loader2 size={12} className="animate-spin" />
            Loading…
          </div>
        )}

        {!treeLoading && treeError && (
          <div className="px-3 py-3 text-2xs text-nx-warning leading-relaxed">
            {treeError}
          </div>
        )}

        {!treeLoading && !treeError && tree.map((node) => (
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
