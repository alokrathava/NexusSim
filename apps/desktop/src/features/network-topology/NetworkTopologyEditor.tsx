import { Network, Wifi, Cpu, Camera, Server, Circle, Route, AlertTriangle, Info, CheckCircle2, Loader2, AlertCircle } from 'lucide-react'
import { clsx } from 'clsx'
import { useNetworkTopology } from './useNetworkTopology'
import type { NetNode, NodeKind } from './useNetworkTopology'
import { useProjectStore } from '@/stores/project-store'

// ── Layout engine ──────────────────────────────────────────────────────────

const NODE_W = 134
const NODE_H = 52
const Y_STEP = 120
const CANVAS_W = 700
const CANVAS_PAD = 40

function leafCount(nodeId: string, nodes: NetNode[]): number {
  const children = nodes.filter((n) => n.parentId === nodeId)
  if (children.length === 0) return 1
  return children.reduce((s, c) => s + leafCount(c.id, nodes), 0)
}

function computeLayout(nodes: NetNode[]): Map<string, { x: number; y: number }> {
  const positions = new Map<string, { x: number; y: number }>()
  const roots = nodes.filter((n) => n.parentId === null)
  const usableW = CANVAS_W - CANVAS_PAD * 2

  function place(nodeId: string, xStart: number, xEnd: number, depth: number) {
    const x = (xStart + xEnd) / 2
    const y = CANVAS_PAD + depth * Y_STEP
    positions.set(nodeId, { x, y })
    const children = nodes.filter((n) => n.parentId === nodeId)
    if (children.length === 0) return
    const totalLeaves = children.reduce((s, c) => s + leafCount(c.id, nodes), 0)
    let cursor = xStart
    for (const child of children) {
      const share = ((xEnd - xStart) * leafCount(child.id, nodes)) / totalLeaves
      place(child.id, cursor, cursor + share, depth + 1)
      cursor += share
    }
  }

  const totalLeaves = roots.reduce((s, r) => s + leafCount(r.id, nodes), 0)
  let cursor = CANVAS_PAD
  for (const root of roots) {
    const share = (usableW * leafCount(root.id, nodes)) / totalLeaves
    place(root.id, cursor, cursor + share, 0)
    cursor += share
  }

  return positions
}

function maxDepth(nodes: NetNode[]): number {
  let max = 0
  for (const n of nodes) {
    let depth = 0
    let cur: NetNode | undefined = n
    while (cur?.parentId) {
      depth++
      cur = nodes.find((x) => x.id === cur!.parentId)
    }
    if (depth > max) max = depth
  }
  return max
}

// ── Node icon & colors ─────────────────────────────────────────────────────

const KIND_LABEL: Record<NodeKind, string> = {
  router: 'Router/AP', ap: 'Access Point', esp32: 'ESP32',
  sbc: 'SBC', camera: 'Camera', sensor: 'Sensor', pc: 'PC',
}

function NodeIcon({ kind }: { kind: NodeKind }) {
  const cls = 'text-nx-blue'
  switch (kind) {
    case 'router': case 'ap': return <Wifi   size={14} className={cls} />
    case 'esp32':             return <Cpu    size={14} className={cls} />
    case 'sbc':               return <Server size={14} className={cls} />
    case 'camera':            return <Camera size={14} className={cls} />
    default:                  return <Circle size={14} className={cls} />
  }
}

const STATUS_RING: Record<NetNode['status'], string> = {
  up:      '#22C55E',
  down:    '#EF4444',
  unknown: '#F59E0B',
}

// ── SVG node card ──────────────────────────────────────────────────────────

function SvgNode({
  node,
  x,
  y,
  selected,
  onClick,
}: {
  node: NetNode
  x: number
  y: number
  selected: boolean
  onClick: () => void
}) {
  const rx = x - NODE_W / 2
  const ry = y - NODE_H / 2
  const ring = STATUS_RING[node.status]

  return (
    <g onClick={onClick} style={{ cursor: 'pointer' }}>
      {/* Glow when selected */}
      {selected && (
        <rect
          x={rx - 2} y={ry - 2}
          width={NODE_W + 4} height={NODE_H + 4}
          rx={8} ry={8}
          fill="none"
          stroke="#38BDF8"
          strokeWidth={2}
          opacity={0.6}
        />
      )}
      {/* Card background */}
      <rect
        x={rx} y={ry}
        width={NODE_W} height={NODE_H}
        rx={6} ry={6}
        fill={selected ? '#1A2D3E' : '#131D27'}
        stroke={selected ? '#38BDF8' : '#263241'}
        strokeWidth={selected ? 1.5 : 1}
      />
      {/* Status dot */}
      <circle cx={rx + NODE_W - 10} cy={ry + 10} r={4} fill={ring} />

      {/* Icon area */}
      <foreignObject x={rx + 8} y={ry + 10} width={22} height={22}>
        <div className="flex items-center justify-center w-full h-full">
          <NodeIcon kind={node.kind} />
        </div>
      </foreignObject>

      {/* Name */}
      <text
        x={rx + 34} y={ry + 19}
        fontSize={11}
        fontWeight={600}
        fill={selected ? '#E2E8F0' : '#CBD5E1'}
        dominantBaseline="middle"
      >
        {node.name.length > 14 ? node.name.slice(0, 13) + '…' : node.name}
      </text>

      {/* IP */}
      <text
        x={rx + 34} y={ry + 35}
        fontSize={9.5}
        fontFamily="monospace"
        fill="#64748B"
        dominantBaseline="middle"
      >
        {node.ip}
      </text>

      {/* Kind label */}
      <text
        x={rx + 8} y={ry + 46}
        fontSize={8.5}
        fill="#475569"
        dominantBaseline="middle"
      >
        {KIND_LABEL[node.kind]}
      </text>
    </g>
  )
}

// ── Main editor ────────────────────────────────────────────────────────────

export function NetworkTopologyEditor() {
  const activeProjectPath = useProjectStore((s) => s.activeProjectPath)
  const {
    nodes,
    validations,
    selectedNodeId,
    setSelectedNodeId,
    fromId,
    setFromId,
    toId,
    setToId,
    pathResult,
    resolvePath,
    loading,
    error,
    reload,
  } = useNetworkTopology(activeProjectPath)

  const positions = computeLayout(nodes)
  const depth = maxDepth(nodes)
  const svgH = CANVAS_PAD * 2 + (depth + 1) * Y_STEP + NODE_H

  return (
    <div className="flex-1 flex flex-col min-h-0 bg-nx-bg">

      {/* ── Toolbar ──────────────────────────────────────────────────────── */}
      <div className="flex items-center gap-2 px-3 h-10 border-b border-nx-border shrink-0 bg-nx-panel">
        <Network size={13} className="text-nx-blue" />
        <span className="text-xs font-semibold text-nx-text-2">Network Topology</span>

        <div className="w-px h-4 bg-nx-border mx-1" />

        {/* Path resolver */}
        <Route size={11} className="text-nx-muted" />
        <span className="text-[11px] text-nx-muted">Resolve path:</span>

        <select
          value={fromId}
          onChange={(e) => setFromId(e.target.value)}
          className="h-7 px-2 rounded border border-nx-border bg-nx-bg-2 text-nx-text-2 text-xs focus:outline-none focus:border-nx-blue"
        >
          {nodes.map((n) => (
            <option key={n.id} value={n.id}>{n.name}</option>
          ))}
        </select>

        <span className="text-nx-muted text-[11px]">→</span>

        <select
          value={toId}
          onChange={(e) => setToId(e.target.value)}
          className="h-7 px-2 rounded border border-nx-border bg-nx-bg-2 text-nx-text-2 text-xs focus:outline-none focus:border-nx-blue"
        >
          {nodes.map((n) => (
            <option key={n.id} value={n.id}>{n.name}</option>
          ))}
        </select>

        <button
          onClick={resolvePath}
          className="flex items-center gap-1 px-3 h-7 rounded text-xs font-medium bg-nx-blue text-nx-bg hover:bg-sky-400 transition-colors"
        >
          Resolve
        </button>

        {pathResult && (
          <span
            className={clsx(
              'text-[11px] font-medium ml-1',
              pathResult.reachable ? 'text-nx-success' : 'text-nx-error',
            )}
          >
            {pathResult.reachable
              ? `${pathResult.estimatedLatencyMs}ms · ${pathResult.hops.join(' → ')}`
              : 'Unreachable'}
          </span>
        )}
      </div>

      {/* ── Loading / error / empty states ───────────────────────────────── */}
      {loading && (
        <div className="flex-1 flex items-center justify-center text-nx-muted gap-2">
          <Loader2 size={14} className="animate-spin" />
          <span className="text-xs">Loading network topology…</span>
        </div>
      )}

      {!loading && error && (
        <div className="flex-1 flex flex-col items-center justify-center text-nx-error gap-2">
          <AlertCircle size={20} />
          <span className="text-xs">{error}</span>
          <button onClick={reload} className="text-xs text-nx-blue hover:underline">Retry</button>
        </div>
      )}

      {!loading && !error && nodes.length === 0 && (
        <div className="flex-1 flex flex-col items-center justify-center text-nx-muted gap-3">
          <Network size={28} className="text-nx-border" />
          <div className="text-center">
            <p className="text-sm font-medium">No network topology configured</p>
            <p className="text-xs mt-1 text-nx-muted">
              Add network nodes to your project to see the topology here.
            </p>
          </div>
        </div>
      )}

      {/* ── SVG canvas ───────────────────────────────────────────────────── */}
      {!loading && !error && nodes.length > 0 && (
      <div className="flex-1 overflow-auto relative">
        <div
          className="absolute inset-0 opacity-[0.03]"
          style={{
            backgroundImage: 'radial-gradient(circle, #38BDF8 1px, transparent 1px)',
            backgroundSize: '24px 24px',
          }}
        />
        <svg
          width={CANVAS_W}
          height={svgH}
          style={{ minWidth: CANVAS_W, minHeight: svgH }}
          className="relative"
        >
          {/* Connection lines */}
          {nodes.map((node) => {
            if (!node.parentId) return null
            const from = positions.get(node.parentId)
            const to   = positions.get(node.id)
            if (!from || !to) return null

            const x1 = from.x
            const y1 = from.y + NODE_H / 2
            const x2 = to.x
            const y2 = to.y - NODE_H / 2
            const cy = (y1 + y2) / 2

            return (
              <path
                key={`edge-${node.id}`}
                d={`M ${x1} ${y1} C ${x1} ${cy}, ${x2} ${cy}, ${x2} ${y2}`}
                fill="none"
                stroke="#263241"
                strokeWidth={1.5}
                strokeDasharray={node.status === 'unknown' ? '4 3' : undefined}
              />
            )
          })}

          {/* Nodes */}
          {nodes.map((node) => {
            const pos = positions.get(node.id)
            if (!pos) return null
            return (
              <SvgNode
                key={node.id}
                node={node}
                x={pos.x}
                y={pos.y}
                selected={selectedNodeId === node.id}
                onClick={() =>
                  setSelectedNodeId(selectedNodeId === node.id ? null : node.id)
                }
              />
            )
          })}
        </svg>
      </div>
      )}

      {/* ── Validation bar ───────────────────────────────────────────────── */}
      {!loading && !error && nodes.length > 0 && (
        <>
          <div className="shrink-0 border-t border-nx-border bg-nx-panel">
            {validations.map((v) => (
              <div
                key={v.id}
                className={clsx(
                  'flex items-start gap-2 px-3 py-1.5 text-[11px] border-b border-nx-border/50 last:border-0',
                  v.severity === 'error'   && 'text-nx-error',
                  v.severity === 'warning' && 'text-nx-warning',
                  v.severity === 'info'    && 'text-nx-muted',
                )}
              >
                {v.severity === 'error'   && <AlertTriangle size={11} className="shrink-0 mt-0.5" />}
                {v.severity === 'warning' && <AlertTriangle size={11} className="shrink-0 mt-0.5" />}
                {v.severity === 'info'    && <Info          size={11} className="shrink-0 mt-0.5" />}
                <span>{v.message}</span>
              </div>
            ))}
            {validations.length === 0 && (
              <div className="flex items-center gap-2 px-3 py-1.5 text-[11px] text-nx-success">
                <CheckCircle2 size={11} />
                <span>Network validation passed.</span>
              </div>
            )}
          </div>

          {/* ── Status bar ───────────────────────────────────────────────────── */}
          <div className="flex items-center gap-4 px-3 h-6 border-t border-nx-border shrink-0 bg-nx-panel text-[10px]">
            <span className="text-nx-muted">{nodes.length} nodes</span>
            <div className="flex-1" />
            <span className="text-nx-muted opacity-50">Virtual network from C++ NetworkEngine</span>
          </div>
        </>
      )}
    </div>
  )
}
