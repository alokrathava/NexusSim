import { useCallback, useRef } from 'react'
import type { SchematicConnection, SchematicPin, SchematicSymbol } from './types'

// ── Constants ─────────────────────────────────────────────────────────────────

const HEADER_H = 40

const STATUS_STROKE: Record<string, string> = {
  ok:      '#334155',
  warning: '#D97706',
  error:   '#EF4444',
}

// ── VCC power symbol ──────────────────────────────────────────────────────────

function VccSymbol({ x, y, label }: { x: number; y: number; label: string }) {
  return (
    <g>
      <line x1={x} y1={y} x2={x} y2={y - 14} stroke="#B45309" strokeWidth={1.5} />
      <line x1={x - 10} y1={y - 14} x2={x + 10} y2={y - 14} stroke="#B45309" strokeWidth={1.5} />
      <text
        x={x}
        y={y - 20}
        textAnchor="middle"
        fontSize={8}
        fontFamily="monospace"
        fill="#B45309"
        fontWeight="bold"
      >
        {label}
      </text>
    </g>
  )
}

// ── GND symbol ────────────────────────────────────────────────────────────────

function GndSymbol({ x, y }: { x: number; y: number }) {
  return (
    <g>
      <line x1={x} y1={y} x2={x} y2={y + 8} stroke="#6B7280" strokeWidth={1.5} />
      <line x1={x - 12} y1={y + 8}  x2={x + 12} y2={y + 8}  stroke="#6B7280" strokeWidth={1.5} />
      <line x1={x - 8}  y1={y + 14} x2={x + 8}  y2={y + 14} stroke="#6B7280" strokeWidth={1.5} />
      <line x1={x - 4}  y1={y + 20} x2={x + 4}  y2={y + 20} stroke="#6B7280" strokeWidth={1.5} />
    </g>
  )
}

// ── Symbol component ──────────────────────────────────────────────────────────

function Symbol({ sym, showNetLabels }: { sym: SchematicSymbol; showNetLabels: boolean }) {
  const stroke = STATUS_STROKE[sym.status] ?? STATUS_STROKE.ok
  const headerSep = sym.y + HEADER_H - 2

  const bodyH = sym.h

  return (
    <g>
      {/* Body */}
      <rect
        x={sym.x}
        y={sym.y}
        width={sym.w}
        height={bodyH}
        rx={2}
        fill={sym.categoryColor}
        stroke={stroke}
        strokeWidth={sym.status !== 'ok' ? 1.5 : 1}
      />

      {/* Header separator */}
      <line
        x1={sym.x}
        y1={headerSep}
        x2={sym.x + sym.w}
        y2={headerSep}
        stroke="#374151"
        strokeWidth={0.75}
      />

      {/* Reference designator */}
      <text
        x={sym.x + 8}
        y={sym.y + 16}
        fontSize={11}
        fontFamily="monospace"
        fontWeight="bold"
        fill="#F1F5F9"
        dominantBaseline="auto"
      >
        {sym.refDes}
      </text>

      {/* Component name */}
      <text
        x={sym.x + 8}
        y={sym.y + 32}
        fontSize={9}
        fontFamily="sans-serif"
        fill="#94A3B8"
        dominantBaseline="auto"
      >
        {sym.name.length > 18 ? sym.name.slice(0, 17) + '…' : sym.name}
      </text>

      {/* Diagnostic count badge */}
      {sym.diagnosticCount > 0 && (
        <>
          <circle cx={sym.x + sym.w - 10} cy={sym.y + 10} r={8}
            fill={sym.status === 'error' ? '#EF4444' : '#D97706'} />
          <text x={sym.x + sym.w - 10} y={sym.y + 10}
            textAnchor="middle" dominantBaseline="central"
            fontSize={8} fontWeight="bold" fill="white">
            {sym.diagnosticCount}
          </text>
        </>
      )}

      {/* Left (power) pins */}
      {sym.leftPins.map((pin) => (
        <LeftPin key={pin.id} pin={pin} symX={sym.x} showLabel={showNetLabels} />
      ))}

      {/* Right (signal) pins */}
      {sym.rightPins.map((pin) => (
        <RightPin key={pin.id} pin={pin} symX={sym.x} symW={sym.w} showLabel={showNetLabels} />
      ))}

      {/* GND symbol */}
      {sym.hasGnd && <GndSymbol x={sym.gndX} y={sym.gndY} />}
    </g>
  )
}

function LeftPin({
  pin,
  symX,
  showLabel,
}: {
  pin: SchematicPin
  symX: number
  showLabel: boolean
}) {
  return (
    <g>
      {/* Stub */}
      <line
        x1={symX}
        y1={pin.y}
        x2={pin.x}
        y2={pin.y}
        stroke="#475569"
        strokeWidth={1}
      />
      {/* VCC symbol at endpoint */}
      <VccSymbol x={pin.x} y={pin.y} label={pin.label} />
      {/* Optional label */}
      {showLabel && (
        <text
          x={symX - 4}
          y={pin.y + 4}
          textAnchor="end"
          fontSize={8}
          fontFamily="monospace"
          fill="#64748B"
        >
          {pin.label}
        </text>
      )}
    </g>
  )
}

function RightPin({
  pin,
  symX,
  symW,
  showLabel,
}: {
  pin: SchematicPin
  symX: number
  symW: number
  showLabel: boolean
}) {
  const bodyRight = symX + symW
  return (
    <g>
      {/* Stub */}
      <line
        x1={bodyRight}
        y1={pin.y}
        x2={pin.x}
        y2={pin.y}
        stroke="#475569"
        strokeWidth={1}
      />
      {/* Dot at body edge */}
      <circle cx={bodyRight} cy={pin.y} r={2} fill="#475569" />
      {/* Label */}
      {showLabel && (
        <text
          x={bodyRight + 4}
          y={pin.y + 4}
          textAnchor="start"
          fontSize={8}
          fontFamily="monospace"
          fill="#64748B"
        >
          {pin.label}
        </text>
      )}
    </g>
  )
}

// ── Connection ────────────────────────────────────────────────────────────────

function Connection({
  conn,
  showNetLabels,
}: {
  conn: SchematicConnection
  showNetLabels: boolean
}) {
  const stroke = conn.hasWarning ? '#D97706' : '#0369A1'
  const { fromX, fromY, toX, toY, midX, midY } = conn

  // Cubic bezier: control points hug the endpoints horizontally
  const tension = Math.max(60, Math.abs(fromX - toX) * 0.45)
  const d = `M ${fromX} ${fromY} C ${fromX + tension} ${fromY} ${toX - tension} ${toY} ${toX} ${toY}`

  return (
    <g>
      <path
        d={d}
        fill="none"
        stroke={stroke}
        strokeWidth={1.25}
        strokeDasharray={conn.hasWarning ? '5 3' : undefined}
        opacity={0.85}
      />
      {/* Arrow head at destination */}
      <circle cx={toX} cy={toY} r={2.5} fill={stroke} />
      {/* Net label */}
      {showNetLabels && (
        <text
          x={midX}
          y={midY - 6}
          textAnchor="middle"
          fontSize={8}
          fontFamily="monospace"
          fill={conn.hasWarning ? '#D97706' : '#0369A1'}
          opacity={0.8}
        >
          {conn.netName}
        </text>
      )}
    </g>
  )
}

// ── Canvas ────────────────────────────────────────────────────────────────────

interface SchematicCanvasProps {
  symbols: SchematicSymbol[]
  connections: SchematicConnection[]
  zoom: number
  pan: { x: number; y: number }
  showNetLabels: boolean
  onZoomChange: (z: number) => void
  onPanChange: (p: { x: number; y: number }) => void
}

export function SchematicCanvas({
  symbols,
  connections,
  zoom,
  pan,
  showNetLabels,
  onZoomChange,
  onPanChange,
}: SchematicCanvasProps) {
  const isDraggingRef = useRef(false)
  const lastPosRef = useRef({ x: 0, y: 0 })

  const onMouseDown = useCallback(
    (e: React.MouseEvent<SVGSVGElement>) => {
      if ((e.target as Element).tagName !== 'svg' && (e.target as Element).tagName !== 'rect') return
      isDraggingRef.current = true
      lastPosRef.current = { x: e.clientX, y: e.clientY }
    },
    [],
  )

  const onMouseMove = useCallback(
    (e: React.MouseEvent<SVGSVGElement>) => {
      if (!isDraggingRef.current) return
      const dx = e.clientX - lastPosRef.current.x
      const dy = e.clientY - lastPosRef.current.y
      lastPosRef.current = { x: e.clientX, y: e.clientY }
      onPanChange({ x: pan.x + dx, y: pan.y + dy })
    },
    [pan, onPanChange],
  )

  const onMouseUp = useCallback(() => {
    isDraggingRef.current = false
  }, [])

  const onWheel = useCallback(
    (e: React.WheelEvent<SVGSVGElement>) => {
      e.preventDefault()
      const delta = e.deltaY > 0 ? -0.08 : 0.08
      onZoomChange(Math.max(0.2, Math.min(2.5, zoom + delta)))
    },
    [zoom, onZoomChange],
  )

  return (
    <svg
      width="100%"
      height="100%"
      style={{ cursor: isDraggingRef.current ? 'grabbing' : 'grab' }}
      onMouseDown={onMouseDown}
      onMouseMove={onMouseMove}
      onMouseUp={onMouseUp}
      onMouseLeave={onMouseUp}
      onWheel={onWheel}
    >
      {/* Background dot pattern */}
      <defs>
        <pattern id="sch-dots" x="0" y="0" width={24 * zoom} height={24 * zoom} patternUnits="userSpaceOnUse"
          patternTransform={`translate(${pan.x % (24 * zoom)} ${pan.y % (24 * zoom)})`}>
          <circle cx={12 * zoom} cy={12 * zoom} r={0.6} fill="#334155" opacity={0.4} />
        </pattern>
      </defs>
      <rect width="100%" height="100%" fill="url(#sch-dots)" />

      <g transform={`translate(${pan.x}, ${pan.y}) scale(${zoom})`}>
        {/* Connections behind symbols */}
        {connections.map((c) => (
          <Connection key={c.id} conn={c} showNetLabels={showNetLabels} />
        ))}
        {/* Symbols on top */}
        {symbols.map((s) => (
          <Symbol key={s.instanceId} sym={s} showNetLabels={showNetLabels} />
        ))}
      </g>
    </svg>
  )
}
