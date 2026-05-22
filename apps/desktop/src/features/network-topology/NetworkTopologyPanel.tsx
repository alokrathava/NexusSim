import { Network, Wifi, Cpu, Camera, Server, Circle } from 'lucide-react'
import { clsx } from 'clsx'
import { useNetworkTopology } from './useNetworkTopology'
import type { NodeKind, NetNode } from './useNetworkTopology'
import { useProjectStore } from '@/stores/project-store'

const KIND_ICON: Record<NodeKind, React.ReactNode> = {
  router: <Wifi   size={13} />,
  ap:     <Wifi   size={13} />,
  esp32:  <Cpu    size={13} />,
  sbc:    <Server size={13} />,
  camera: <Camera size={13} />,
  sensor: <Circle size={13} />,
  pc:     <Server size={13} />,
}

const STATUS_DOT: Record<NetNode['status'], string> = {
  up:      'bg-nx-success',
  down:    'bg-nx-error',
  unknown: 'bg-nx-warning',
}

function NodeRow({
  node,
  depth,
  selected,
  onSelect,
}: {
  node: NetNode
  depth: number
  selected: boolean
  onSelect: () => void
}) {
  return (
    <button
      onClick={onSelect}
      style={{ paddingLeft: `${8 + depth * 14}px` }}
      className={clsx(
        'w-full flex items-center gap-2 h-7 pr-2 text-xs transition-colors select-none',
        selected
          ? 'bg-nx-blue/20 text-nx-text'
          : 'text-nx-text-2 hover:bg-nx-panel-hov hover:text-nx-text',
      )}
    >
      <span className="text-nx-muted shrink-0">{KIND_ICON[node.kind]}</span>
      <span className="truncate flex-1 text-left">{node.name}</span>
      <span className={clsx('w-1.5 h-1.5 rounded-full shrink-0', STATUS_DOT[node.status])} />
    </button>
  )
}

function renderTree(
  nodeId: string,
  nodes: NetNode[],
  selectedId: string | null,
  onSelect: (id: string) => void,
  depth: number,
): React.ReactNode {
  const node = nodes.find((n) => n.id === nodeId)
  if (!node) return null
  const children = nodes.filter((n) => n.parentId === nodeId)

  return (
    <div key={nodeId}>
      <NodeRow
        node={node}
        depth={depth}
        selected={selectedId === nodeId}
        onSelect={() => onSelect(selectedId === nodeId ? '' : nodeId)}
      />
      {children.map((c) => renderTree(c.id, nodes, selectedId, onSelect, depth + 1))}
    </div>
  )
}

export function NetworkTopologyPanel() {
  const projectPath = useProjectStore((s) => s.activeProjectPath)
  const { nodes, validations, selectedNodeId, setSelectedNodeId, selectedNode } =
    useNetworkTopology(projectPath)

  const roots = nodes.filter((n) => n.parentId === null)
  const errCount  = validations.filter((v) => v.severity === 'error').length
  const warnCount = validations.filter((v) => v.severity === 'warning').length

  return (
    <div className="flex flex-col h-full overflow-hidden">
      {/* Header */}
      <div className="flex items-center gap-2 px-3 h-9 border-b border-nx-border shrink-0">
        <Network size={13} className="text-nx-blue" />
        <span className="text-xs font-semibold text-nx-text-2 uppercase tracking-wider flex-1">
          Network
        </span>
        {warnCount > 0 && (
          <span className="text-[10px] text-nx-warning font-medium">{warnCount}W</span>
        )}
        {errCount > 0 && (
          <span className="text-[10px] text-nx-error font-medium">{errCount}E</span>
        )}
      </div>

      {/* Node tree */}
      <div className="flex-1 overflow-y-auto py-1">
        {roots.map((r) => renderTree(r.id, nodes, selectedNodeId, setSelectedNodeId, 0))}
      </div>

      {/* Selected node detail */}
      {selectedNode && (
        <div className="border-t border-nx-border p-3 text-[11px] space-y-1 bg-nx-bg-2 shrink-0">
          <p className="font-semibold text-nx-text truncate">{selectedNode.name}</p>
          <div className="flex justify-between">
            <span className="text-nx-muted">IP</span>
            <span className="text-nx-text-2 font-mono">{selectedNode.ip}</span>
          </div>
          <div className="flex justify-between">
            <span className="text-nx-muted">Subnet</span>
            <span className="text-nx-text-2 font-mono">{selectedNode.subnet}</span>
          </div>
          {selectedNode.latencyMs !== undefined && (
            <div className="flex justify-between">
              <span className="text-nx-muted">Latency</span>
              <span className="text-nx-text-2">{selectedNode.latencyMs} ms</span>
            </div>
          )}
          <div className="flex justify-between">
            <span className="text-nx-muted">Status</span>
            <span
              className={clsx(
                'capitalize font-medium',
                selectedNode.status === 'up'
                  ? 'text-nx-success'
                  : selectedNode.status === 'down'
                  ? 'text-nx-error'
                  : 'text-nx-warning',
              )}
            >
              {selectedNode.status}
            </span>
          </div>
        </div>
      )}
    </div>
  )
}
