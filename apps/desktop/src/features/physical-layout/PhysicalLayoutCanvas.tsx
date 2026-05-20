import type { CenterOfGravity, Direction, LayerId, PhysicalPlacement } from './types'

// ── Canvas coordinate system ──────────────────────────────────────────────────

const VB_W = 700
const VB_H = 460
const BOUND_X = 30
const BOUND_Y = 30
const BOUND_W = 640
const BOUND_H = 400

function pX(p: number) { return BOUND_X + (p / 100) * BOUND_W }
function pY(p: number) { return BOUND_Y + (p / 100) * BOUND_H }
function pW(p: number) { return (p / 100) * BOUND_W }
function pH(p: number) { return (p / 100) * BOUND_H }

// ── Direction helpers ─────────────────────────────────────────────────────────

const DIR_ANGLE: Record<Direction, number> = { N: 0, E: 90, S: 180, W: -90 }

// ── FOV cone + direction arrow ────────────────────────────────────────────────

function FovCone({
  cx, cy, fovAngleDeg, direction,
}: {
  cx: number
  cy: number
  fovAngleDeg: number
  direction: Direction
}) {
  const half = (fovAngleDeg / 2) * (Math.PI / 180)
  const len = 70
  const lx = -Math.sin(half) * len
  const ly = -Math.cos(half) * len
  const rx = Math.sin(half) * len
  const ry = -Math.cos(half) * len
  const angle = DIR_ANGLE[direction]

  return (
    <g transform={`translate(${cx}, ${cy}) rotate(${angle})`}>
      {/* FOV cone */}
      <path
        d={`M 0 0 L ${lx} ${ly} L ${rx} ${ry} Z`}
        fill="#16A34A"
        fillOpacity={0.15}
        stroke="#16A34A"
        strokeOpacity={0.4}
        strokeWidth={0.75}
      />
      {/* Direction arrow */}
      <line x1={0} y1={0} x2={0} y2={-28}
        stroke="#16A34A" strokeWidth={1.5} opacity={0.7} />
      <polygon
        points={`0,${-35} -4,${-27} 4,${-27}`}
        fill="#16A34A"
        opacity={0.8}
      />
    </g>
  )
}

// ── Direction arrow (for non-FOV components) ──────────────────────────────────

function DirArrow({ cx, cy, direction }: { cx: number; cy: number; direction: Direction }) {
  const angle = DIR_ANGLE[direction]
  return (
    <g transform={`translate(${cx}, ${cy}) rotate(${angle})`}>
      <line x1={0} y1={0} x2={0} y2={-22}
        stroke="#38BDF8" strokeWidth={1.5} opacity={0.7} />
      <polygon points={`0,${-28} -3.5,${-20} 3.5,${-20}`} fill="#38BDF8" opacity={0.8} />
    </g>
  )
}

// ── Heat zone ─────────────────────────────────────────────────────────────────

function HeatZone({ cx, cy, rw, rh }: { cx: number; cy: number; rw: number; rh: number }) {
  const r = Math.max(rw, rh) * 0.75 + 10
  return (
    <ellipse
      cx={cx}
      cy={cy}
      rx={r}
      ry={r * 0.8}
      fill="#EF4444"
      fillOpacity={0.12}
      stroke="#EF4444"
      strokeOpacity={0.25}
      strokeWidth={0.75}
    />
  )
}

// ── Validation marker ─────────────────────────────────────────────────────────

function ValidationMarkerIcon({
  x, y, severity, message,
}: {
  x: number
  y: number
  severity: 'error' | 'warning' | 'info'
  message: string
}) {
  const fill =
    severity === 'error'   ? '#EF4444' :
    severity === 'warning' ? '#D97706' : '#38BDF8'

  return (
    <g transform={`translate(${x}, ${y})`} role="img" aria-label={message}>
      <title>{message}</title>
      <circle r={7} fill={fill} opacity={0.9} />
      <text textAnchor="middle" dominantBaseline="central" fontSize={8} fontWeight="bold" fill="white">
        {severity === 'info' ? 'i' : '!'}
      </text>
    </g>
  )
}

// ── Component placement rect ──────────────────────────────────────────────────

function PlacementRect({ p }: { p: PhysicalPlacement }) {
  const x = pX(p.x)
  const y = pY(p.y)
  const w = pW(p.w)
  const h = pH(p.h)
  const cx = x + w / 2
  const cy = y + h / 2

  return (
    <g>
      {/* Heat zone (drawn first, behind rect) */}
      {p.isHeatSource && <HeatZone cx={cx} cy={cy} rw={w / 2} rh={h / 2} />}

      {/* FOV cone */}
      {p.fovAngleDeg != null && p.direction != null && (
        <FovCone cx={cx} cy={cy} fovAngleDeg={p.fovAngleDeg} direction={p.direction} />
      )}

      {/* Direction arrow (non-FOV) */}
      {p.direction != null && p.fovAngleDeg == null && (
        <DirArrow cx={cx} cy={cy} direction={p.direction} />
      )}

      {/* Component body */}
      <rect
        x={x}
        y={y}
        width={w}
        height={h}
        rx={3}
        fill={p.color}
        fillOpacity={0.8}
        stroke={p.marker
          ? p.marker.severity === 'error'   ? '#EF4444'
          : p.marker.severity === 'warning' ? '#D97706' : '#38BDF8'
          : '#475569'}
        strokeWidth={p.marker ? 1.5 : 0.75}
      />

      {/* Label */}
      <text
        x={cx}
        y={cy}
        textAnchor="middle"
        dominantBaseline="central"
        fontSize={Math.min(10, w / 6)}
        fontFamily="sans-serif"
        fill="white"
        opacity={0.9}
      >
        {p.displayName.length > 14 ? p.displayName.slice(0, 13) + '…' : p.displayName}
      </text>

      {/* Validation marker at top-right corner */}
      {p.marker && (
        <ValidationMarkerIcon
          x={x + w - 2}
          y={y - 2}
          severity={p.marker.severity}
          message={p.marker.message}
        />
      )}
    </g>
  )
}

// ── CoG marker ────────────────────────────────────────────────────────────────

function CogMarker({ cog }: { cog: CenterOfGravity }) {
  const cx = pX(cog.x)
  const cy = pY(cog.y)
  const color =
    cog.quality === 'error'   ? '#EF4444' :
    cog.quality === 'warning' ? '#D97706' : '#38BDF8'

  return (
    <g>
      <circle cx={cx} cy={cy} r={10} fill="none" stroke={color} strokeWidth={1.5}
        strokeDasharray="4 2" opacity={0.8} />
      <line x1={cx - 16} y1={cy} x2={cx + 16} y2={cy} stroke={color} strokeWidth={1} opacity={0.7} />
      <line x1={cx} y1={cy - 16} x2={cx} y2={cy + 16} stroke={color} strokeWidth={1} opacity={0.7} />
      <text x={cx} y={cy - 20} textAnchor="middle" fontSize={8} fill={color} fontFamily="sans-serif">
        CoG
      </text>
    </g>
  )
}

// ── Layer label ───────────────────────────────────────────────────────────────

function LayerLabel({ layer }: { layer: LayerId }) {
  const labels: Record<LayerId, string> = {
    base:   'BASE LAYER',
    middle: 'MIDDLE LAYER',
    upper:  'UPPER LAYER',
    front:  'FRONT SENSOR ZONE',
    rear:   'REAR SERVICE ZONE',
    sides:  'SIDE ZONES',
  }
  return (
    <text
      x={BOUND_X + BOUND_W - 6}
      y={BOUND_Y + 14}
      textAnchor="end"
      fontSize={9}
      fontFamily="monospace"
      fill="#475569"
      fontWeight="bold"
      letterSpacing={1}
    >
      {labels[layer]}
    </text>
  )
}

// ── Main canvas ───────────────────────────────────────────────────────────────

interface PhysicalLayoutCanvasProps {
  placements: PhysicalPlacement[]
  cog: CenterOfGravity
  activeLayer: LayerId
}

export function PhysicalLayoutCanvas({ placements, cog, activeLayer }: PhysicalLayoutCanvasProps) {
  const visible = placements.filter((p) => p.layer === activeLayer)
  const showCog = activeLayer === 'base'

  return (
    <svg
      viewBox={`0 0 ${VB_W} ${VB_H}`}
      width="100%"
      height="100%"
      preserveAspectRatio="xMidYMid meet"
      style={{ maxHeight: '100%' }}
    >
      {/* Background */}
      <rect width={VB_W} height={VB_H} fill="#0F172A" />

      {/* Grid dots */}
      <defs>
        <pattern id="phys-grid" x={0} y={0} width={32} height={32} patternUnits="userSpaceOnUse">
          <circle cx={16} cy={16} r={0.6} fill="#334155" opacity={0.5} />
        </pattern>
      </defs>
      <rect width={VB_W} height={VB_H} fill="url(#phys-grid)" />

      {/* Device boundary */}
      <rect
        x={BOUND_X}
        y={BOUND_Y}
        width={BOUND_W}
        height={BOUND_H}
        rx={8}
        fill="none"
        stroke="#334155"
        strokeWidth={1.5}
        strokeDasharray="8 4"
      />

      {/* Boundary label */}
      <LayerLabel layer={activeLayer} />

      {/* Component placements */}
      {visible.map((p) => (
        <PlacementRect key={p.instanceId} p={p} />
      ))}

      {/* CoG marker (base layer only) */}
      {showCog && <CogMarker cog={cog} />}

      {/* Empty layer message */}
      {visible.length === 0 && (
        <text
          x={BOUND_X + BOUND_W / 2}
          y={BOUND_Y + BOUND_H / 2}
          textAnchor="middle"
          dominantBaseline="central"
          fontSize={13}
          fontFamily="sans-serif"
          fill="#475569"
        >
          No components placed on this layer
        </text>
      )}
    </svg>
  )
}
