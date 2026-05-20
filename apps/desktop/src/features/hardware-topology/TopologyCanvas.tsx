import { useCallback, useRef, useState } from 'react'
import type { NodeCategory, TopologyEdge, TopologyNode } from './types'
import { NODE_W, NODE_H } from './useHardwareTopology'

// ── Color maps ────────────────────────────────────────────────────────────────

const CATEGORY_COLORS: Record<
  NodeCategory,
  { bg: string; badge: string; badgeText: string; accent: string }
> = {
  Board:      { bg: '#0f2040', badge: '#1D4ED8', badgeText: '#BAE6FD', accent: '#38BDF8' },
  Power:      { bg: '#2a1a00', badge: '#B45309', badgeText: '#FDE68A', accent: '#F59E0B' },
  Sensor:     { bg: '#1e0f3d', badge: '#6D28D9', badgeText: '#DDD6FE', accent: '#A78BFA' },
  Actuator:   { bg: '#021a0c', badge: '#15803D', badgeText: '#BBF7D0', accent: '#4ADE80' },
  Driver:     { bg: '#2a0f00', badge: '#C2410C', badgeText: '#FED7AA', accent: '#FB923C' },
  Network:    { bg: '#051428', badge: '#0369A1', badgeText: '#BAE6FD', accent: '#38BDF8' },
  Input:      { bg: '#0a1f0a', badge: '#166534', badgeText: '#BBF7D0', accent: '#4ADE80' },
  Mechanical: { bg: '#111111', badge: '#374151', badgeText: '#D1D5DB', accent: '#6B7280' },
  Display:    { bg: '#160a2e', badge: '#7E22CE', badgeText: '#E9D5FF', accent: '#C084FC' },
  Unknown:    { bg: '#111827', badge: '#1F2937', badgeText: '#9CA3AF', accent: '#6B7280' },
}

const EDGE_STROKE: Record<'power' | 'ground' | 'signal', string> = {
  power:  '#B45309',
  ground: '#374151',
  signal: '#0369A1',
}

const WARN_STROKE = '#D97706'

// ── Node card ─────────────────────────────────────────────────────────────────

interface NodeCardProps {
  node: TopologyNode
  selected: boolean
  onClick: () => void
}

function NodeCard({ node, selected, onClick }: NodeCardProps) {
  const colors = CATEGORY_COLORS[node.category]

  const borderColor =
    node.status === 'error'
      ? '#EF4444'
      : node.status === 'warning'
      ? '#D97706'
      : selected
      ? colors.accent
      : '#263241'

  return (
    <div
      className="absolute flex flex-col rounded-lg overflow-hidden cursor-pointer"
      style={{
        left: node.x,
        top: node.y,
        width: NODE_W,
        height: NODE_H,
        background: colors.bg,
        border: `1.5px solid ${borderColor}`,
        boxShadow: selected
          ? `0 0 0 3px ${colors.accent}30`
          : '0 2px 8px #00000060',
        transition: 'border-color 0.15s, box-shadow 0.15s',
        zIndex: selected ? 10 : 1,
      }}
      onClick={(e) => {
        e.stopPropagation()
        onClick()
      }}
    >
      {/* Category badge + status */}
      <div className="flex items-center justify-between px-2.5 pt-2 pb-1 shrink-0">
        <span
          className="text-[9px] font-semibold px-1.5 py-0.5 rounded"
          style={{ background: colors.badge, color: colors.badgeText }}
        >
          {node.category}
        </span>
        {node.status !== 'ok' && (
          <span
            className="text-[9px] font-medium"
            style={{ color: node.status === 'error' ? '#EF4444' : '#D97706' }}
          >
            {node.status === 'error' ? '● Error' : '▲ Warn'}
          </span>
        )}
      </div>

      {/* Display name + component ID */}
      <div className="px-2.5 shrink-0">
        <p
          className="text-[12px] font-semibold leading-tight truncate"
          style={{ color: '#E5E7EB' }}
        >
          {node.displayName}
        </p>
        <p className="text-[9px] leading-tight truncate" style={{ color: '#4B5563' }}>
          {node.componentId}
        </p>
      </div>

      {/* Interfaces */}
      <div className="px-2.5 pt-1 flex-1 overflow-hidden">
        <p
          className="text-[9px] leading-relaxed line-clamp-2"
          style={{ color: colors.accent }}
        >
          {node.interfaces.join(' · ') || '–'}
        </p>
      </div>

      {/* Footer: instanceId + diagnostic count */}
      <div
        className="px-2.5 py-1 text-[9px] shrink-0 flex items-center justify-between"
        style={{ borderTop: '1px solid #1e2532', color: '#4B5563' }}
      >
        <span className="truncate">{node.instanceId}</span>
        {node.diagnosticCount > 0 && (
          <span style={{ color: '#D97706', flexShrink: 0, marginLeft: 4 }}>
            {node.diagnosticCount}▲
          </span>
        )}
      </div>
    </div>
  )
}

// ── Edge SVG layer ────────────────────────────────────────────────────────────

interface EdgesLayerProps {
  edges: TopologyEdge[]
  nodeMap: Map<string, TopologyNode>
  worldW: number
  worldH: number
}

function EdgesLayer({ edges, nodeMap, worldW, worldH }: EdgesLayerProps) {
  function center(id: string) {
    const n = nodeMap.get(id)
    return n ? { x: n.x + NODE_W / 2, y: n.y + NODE_H / 2 } : null
  }

  return (
    <svg
      className="absolute top-0 left-0 pointer-events-none"
      width={worldW}
      height={worldH}
    >
      {edges.map((edge) => {
        const from = center(edge.fromId)
        const to = center(edge.toId)
        if (!from || !to) return null

        const stroke = edge.hasWarning ? WARN_STROKE : EDGE_STROKE[edge.netType]
        const midX = (from.x + to.x) / 2
        const midY = (from.y + to.y) / 2
        const cpY = (from.y + to.y) / 2
        const d = `M ${from.x} ${from.y} C ${from.x} ${cpY}, ${to.x} ${cpY}, ${to.x} ${to.y}`

        return (
          <g key={edge.id}>
            <path
              d={d}
              stroke={stroke}
              strokeWidth={1.5}
              fill="none"
              opacity={0.75}
              strokeDasharray={
                edge.netType === 'ground' ? '4 3' : undefined
              }
            />
            {/* Arrowhead at destination */}
            <circle cx={to.x} cy={to.y} r={3} fill={stroke} opacity={0.85} />
            {/* Net name label */}
            <rect
              x={midX - 18}
              y={midY - 8}
              width={36}
              height={14}
              rx={3}
              fill="#0E1117"
              opacity={0.9}
            />
            <text
              x={midX}
              y={midY + 4}
              textAnchor="middle"
              fontSize={8}
              fill={stroke}
              fontFamily="'JetBrains Mono', monospace"
            >
              {edge.netName}
            </text>
          </g>
        )
      })}
    </svg>
  )
}

// ── Main canvas ───────────────────────────────────────────────────────────────

export interface TopologyCanvasProps {
  nodes: TopologyNode[]
  edges: TopologyEdge[]
  zoom: number
  pan: { x: number; y: number }
  onZoomChange: (z: number) => void
  onPanChange: (p: { x: number; y: number }) => void
}

export function TopologyCanvas({
  nodes,
  edges,
  zoom,
  pan,
  onZoomChange,
  onPanChange,
}: TopologyCanvasProps) {
  const [selectedId, setSelectedId] = useState<string | null>(null)
  const dragRef = useRef<{
    startX: number
    startY: number
    panX: number
    panY: number
    moved: boolean
  } | null>(null)

  const worldW = nodes.length
    ? Math.max(...nodes.map((n) => n.x + NODE_W)) + 120
    : 800
  const worldH = nodes.length
    ? Math.max(...nodes.map((n) => n.y + NODE_H)) + 100
    : 600

  const nodeMap = new Map(nodes.map((n) => [n.instanceId, n]))

  const handleWheel = useCallback(
    (e: React.WheelEvent) => {
      e.preventDefault()
      onZoomChange(Math.max(0.2, Math.min(2.5, zoom + e.deltaY * -0.001)))
    },
    [zoom, onZoomChange],
  )

  const handleBgMouseDown = useCallback(
    (e: React.MouseEvent) => {
      if (e.button !== 0) return
      dragRef.current = {
        startX: e.clientX,
        startY: e.clientY,
        panX: pan.x,
        panY: pan.y,
        moved: false,
      }
    },
    [pan],
  )

  const handleMouseMove = useCallback(
    (e: React.MouseEvent) => {
      if (!dragRef.current) return
      dragRef.current.moved = true
      onPanChange({
        x: dragRef.current.panX + (e.clientX - dragRef.current.startX),
        y: dragRef.current.panY + (e.clientY - dragRef.current.startY),
      })
    },
    [onPanChange],
  )

  const handleMouseUp = useCallback(() => {
    dragRef.current = null
  }, [])

  const handleBgClick = useCallback(() => {
    setSelectedId(null)
  }, [])

  return (
    <div
      className="relative flex-1 overflow-hidden select-none"
      style={{ cursor: dragRef.current?.moved ? 'grabbing' : 'grab' }}
      onWheel={handleWheel}
      onMouseMove={handleMouseMove}
      onMouseUp={handleMouseUp}
      onMouseLeave={handleMouseUp}
    >
      {/* Dot-grid background */}
      <div
        className="absolute inset-0 pointer-events-none"
        style={{
          backgroundImage: 'radial-gradient(circle, #263241 1px, transparent 1px)',
          backgroundSize: '24px 24px',
        }}
      />

      {/* Transformed world */}
      <div
        className="absolute top-0 left-0"
        style={{
          transform: `translate(${pan.x}px, ${pan.y}px) scale(${zoom})`,
          transformOrigin: '0 0',
          width: worldW,
          height: worldH,
        }}
      >
        {/* Background drag surface (below SVG and nodes) */}
        <div
          className="absolute inset-0"
          onMouseDown={handleBgMouseDown}
          onClick={handleBgClick}
        />

        {/* Edges */}
        <EdgesLayer edges={edges} nodeMap={nodeMap} worldW={worldW} worldH={worldH} />

        {/* Node cards */}
        {nodes.map((node) => (
          <NodeCard
            key={node.instanceId}
            node={node}
            selected={selectedId === node.instanceId}
            onClick={() =>
              setSelectedId((prev) =>
                prev === node.instanceId ? null : node.instanceId,
              )
            }
          />
        ))}
      </div>
    </div>
  )
}
