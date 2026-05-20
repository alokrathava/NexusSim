import { useCallback, useEffect, useRef, useState } from 'react'
import {
  listElectricalComponents,
  listNets,
  validateElectrical,
} from '@/services/daemon/daemonCommands'
import type { ElectricalDiagnostic, NetSummary } from '@/services/daemon/daemonTypes'
import type { SchematicConnection, SchematicPin, SchematicSymbol } from './types'

// ── Layout constants ──────────────────────────────────────────────────────────

const SYMBOL_W = 160
const HEADER_H = 40
const PIN_SPACING = 24
const PIN_STUB = 36
const H_GAP = 240
const V_GAP = 130
const LEFT_PAD = 140
const TOP_PAD = 80

// ── Category / reference designator helpers ───────────────────────────────────

type NodeCategory =
  | 'Power' | 'Board' | 'Driver' | 'Sensor' | 'Actuator'
  | 'Input' | 'Network' | 'Display' | 'Mechanical' | 'Unknown'

const CATEGORY_ROW: NodeCategory[] = [
  'Power', 'Board', 'Driver', 'Sensor', 'Actuator',
  'Input', 'Network', 'Display', 'Mechanical', 'Unknown',
]

function categoryFrom(componentId: string): NodeCategory {
  const p = componentId.split('.')[0] ?? ''
  switch (p) {
    case 'board':      return 'Board'
    case 'sensor':     return 'Sensor'
    case 'actuator':   return 'Actuator'
    case 'output':     return 'Actuator'
    case 'input':      return 'Input'
    case 'power':      return 'Power'
    case 'driver':     return 'Driver'
    case 'network':    return 'Network'
    case 'mechanical': return 'Mechanical'
    case 'display':    return 'Display'
    default:           return 'Unknown'
  }
}

const CATEGORY_COLORS: Record<NodeCategory, string> = {
  Board:      '#1E3A5F',
  Sensor:     '#14532D',
  Actuator:   '#4A1D96',
  Input:      '#292524',
  Power:      '#451A03',
  Driver:     '#134E4A',
  Network:    '#1E1B4B',
  Display:    '#0C1A2E',
  Mechanical: '#1C1917',
  Unknown:    '#111827',
}

const REF_PREFIXES: Array<[RegExp, string]> = [
  [/^board\./,             'U'],
  [/^sensor\./,            'S'],
  [/actuator\.servo/,      'SRV'],
  [/actuator\.(dcmotor|stepper)/, 'M'],
  [/^output\.led/,         'D'],
  [/^input\.button/,       'SW'],
  [/motordriver/,          'DRV'],
  [/\.battery/,            'BT'],
  [/\.regulator/,          'VR'],
  [/\.bms/,                'BMS'],
  [/^display\./,           'DSP'],
  [/^network\./,           'NW'],
  [/mechanical\.fan/,      'FAN'],
  [/^mechanical\./,        'MECH'],
]

function refDesPrefix(componentId: string): string {
  for (const [rx, pfx] of REF_PREFIXES) {
    if (rx.test(componentId)) return pfx
  }
  return 'U'
}

const POWER_PIN_NAMES = new Set([
  'VCC', 'VIN', '5V', '3V3', 'VOUT', 'VBAT', 'V+', 'VS', 'IN+', '12V', '9V',
])
const GROUND_PIN_NAMES = new Set(['GND', 'GND1', 'GND2', 'AGND', 'DGND', 'GND_A'])

function pinTypeFromNameAndNet(pinId: string, netType: string): 'power' | 'ground' | 'signal' {
  const upper = pinId.toUpperCase()
  if (GROUND_PIN_NAMES.has(upper) || netType === 'ground') return 'ground'
  if (POWER_PIN_NAMES.has(upper) || netType === 'power')   return 'power'
  return 'signal'
}

// ── Symbol builder ────────────────────────────────────────────────────────────

interface RawSymbol {
  instanceId: string
  componentId: string
  refDes: string
  name: string
  category: NodeCategory
  leftPins: Array<{ id: string; label: string }>
  rightPins: Array<{ id: string; label: string }>
  hasGnd: boolean
  status: 'ok' | 'warning' | 'error'
  diagnosticCount: number
}

function buildSymbols(
  components: Array<{ instanceId: string; componentId: string; displayName?: string }>,
  nets: NetSummary[],
  diagnostics: ElectricalDiagnostic[],
): RawSymbol[] {
  // Collect pins per component from nets
  const compPins = new Map<string, Array<{ pin: string; netType: string }>>()
  for (const net of nets) {
    for (const conn of net.connections) {
      const list = compPins.get(conn.instanceId) ?? []
      list.push({ pin: conn.pin, netType: net.type })
      compPins.set(conn.instanceId, list)
    }
  }

  const warnedInstances = new Set(diagnostics.map((d) => d.instanceId).filter(Boolean))
  const diagByInstance = new Map<string, number>()
  for (const d of diagnostics) {
    if (d.instanceId) diagByInstance.set(d.instanceId, (diagByInstance.get(d.instanceId) ?? 0) + 1)
  }

  // Count per prefix for sequential numbering
  const prefixCount = new Map<string, number>()

  return components.map((c) => {
    const pfx = refDesPrefix(c.componentId)
    const idx = (prefixCount.get(pfx) ?? 0) + 1
    prefixCount.set(pfx, idx)

    const cat = categoryFrom(c.componentId)
    const pins = compPins.get(c.instanceId) ?? []

    const leftPins: Array<{ id: string; label: string }> = []
    const rightPins: Array<{ id: string; label: string }> = []
    let hasGnd = false

    const seenPins = new Set<string>()
    for (const { pin, netType } of pins) {
      if (seenPins.has(pin)) continue
      seenPins.add(pin)
      const pt = pinTypeFromNameAndNet(pin, netType)
      if (pt === 'ground') {
        hasGnd = true
      } else if (pt === 'power') {
        leftPins.push({ id: pin, label: pin })
      } else {
        rightPins.push({ id: pin, label: pin })
      }
    }

    // If no pins at all, add a placeholder right pin
    if (leftPins.length === 0 && rightPins.length === 0 && !hasGnd) {
      rightPins.push({ id: 'NC', label: 'NC' })
    }

    const status: 'ok' | 'warning' | 'error' = warnedInstances.has(c.instanceId)
      ? diagnostics.some((d) => d.instanceId === c.instanceId && d.severity === 'error')
        ? 'error'
        : 'warning'
      : 'ok'

    return {
      instanceId: c.instanceId,
      componentId: c.componentId,
      refDes: `${pfx}${idx}`,
      name: c.displayName ?? c.componentId.split('.').pop() ?? c.componentId,
      category: cat,
      leftPins,
      rightPins,
      hasGnd,
      status,
      diagnosticCount: diagByInstance.get(c.instanceId) ?? 0,
    }
  })
}

// ── Auto layout ───────────────────────────────────────────────────────────────

function symbolH(s: RawSymbol): number {
  const maxPins = Math.max(s.leftPins.length, s.rightPins.length, 1)
  return HEADER_H + maxPins * PIN_SPACING + 16
}

function autoLayout(raw: RawSymbol[]): SchematicSymbol[] {
  const groups = new Map<NodeCategory, RawSymbol[]>()
  for (const s of raw) {
    const list = groups.get(s.category) ?? []
    list.push(s)
    groups.set(s.category, list)
  }

  let rowY = TOP_PAD
  const result: SchematicSymbol[] = []

  for (const cat of CATEGORY_ROW) {
    const row = groups.get(cat)
    if (!row || row.length === 0) continue

    const maxH = Math.max(...row.map(symbolH))
    const totalW = row.length * SYMBOL_W + (row.length - 1) * H_GAP
    const canvasW = Math.max(1000, LEFT_PAD * 2 + totalW)
    const startX = (canvasW - totalW) / 2

    row.forEach((s, i) => {
      const x = startX + i * (SYMBOL_W + H_GAP)
      const y = rowY + (maxH - symbolH(s)) / 2  // center vertically in row
      const h = symbolH(s)

      const leftPins: SchematicPin[] = s.leftPins.map((p, pi) => ({
        id: p.id,
        label: p.label,
        type: 'power' as const,
        x: x - PIN_STUB,
        y: y + HEADER_H + 12 + pi * PIN_SPACING,
      }))

      const rightPins: SchematicPin[] = s.rightPins.map((p, pi) => ({
        id: p.id,
        label: p.label,
        type: 'signal' as const,
        x: x + SYMBOL_W + PIN_STUB,
        y: y + HEADER_H + 12 + pi * PIN_SPACING,
      }))

      const gndX = x + SYMBOL_W / 2
      const gndY = y + h

      result.push({
        instanceId: s.instanceId,
        componentId: s.componentId,
        refDes: s.refDes,
        name: s.name,
        x, y, w: SYMBOL_W, h,
        leftPins,
        rightPins,
        hasGnd: s.hasGnd,
        gndX, gndY,
        status: s.status,
        diagnosticCount: s.diagnosticCount,
        categoryColor: CATEGORY_COLORS[s.category],
      })
    })

    rowY += maxH + V_GAP
  }

  return result
}

// ── Connection builder ────────────────────────────────────────────────────────

function buildConnections(
  nets: NetSummary[],
  symbols: SchematicSymbol[],
  diagnostics: ElectricalDiagnostic[],
): SchematicConnection[] {
  const warnedNets = new Set(diagnostics.map((d) => d.netId).filter(Boolean))

  // Build lookup: instanceId.pin → endpoint {x, y}
  const endpointMap = new Map<string, { x: number; y: number }>()
  for (const sym of symbols) {
    for (const pin of sym.leftPins) {
      endpointMap.set(`${sym.instanceId}.${pin.id}`, { x: pin.x, y: pin.y })
    }
    for (const pin of sym.rightPins) {
      endpointMap.set(`${sym.instanceId}.${pin.id}`, { x: pin.x, y: pin.y })
    }
  }

  const connections: SchematicConnection[] = []

  for (const net of nets) {
    if (net.type !== 'signal') continue

    const resolved = net.connections
      .map((c) => ({ ...c, ep: endpointMap.get(`${c.instanceId}.${c.pin}`) }))
      .filter((c): c is typeof c & { ep: { x: number; y: number } } => c.ep !== undefined)

    if (resolved.length < 2) continue

    const hasWarning = warnedNets.has(net.netId)

    for (let i = 0; i < resolved.length - 1; i++) {
      const a = resolved[i].ep
      const b = resolved[i + 1].ep
      connections.push({
        id: `${net.netId}-${i}`,
        netId: net.netId,
        netName: net.name,
        fromX: a.x,
        fromY: a.y,
        toX: b.x,
        toY: b.y,
        midX: (a.x + b.x) / 2,
        midY: (a.y + b.y) / 2,
        hasWarning,
      })
    }
  }

  return connections
}

// ── Hook ─────────────────────────────────────────────────────────────────────

export interface SchematicState {
  symbols: SchematicSymbol[]
  connections: SchematicConnection[]
  diagnosticCount: number
  loading: boolean
  error: string | null
  showNetLabels: boolean
  setShowNetLabels: (v: boolean) => void
  reload: () => void
}

export function useSchematic(projectPath: string | null): SchematicState {
  const [symbols, setSymbols] = useState<SchematicSymbol[]>([])
  const [connections, setConnections] = useState<SchematicConnection[]>([])
  const [diagnosticCount, setDiagnosticCount] = useState(0)
  const [loading, setLoading] = useState(true)
  const [error, setError] = useState<string | null>(null)
  const [showNetLabels, setShowNetLabels] = useState(true)
  const seqRef = useRef(0)

  const load = useCallback(async () => {
    const seq = ++seqRef.current
    setLoading(true)
    setError(null)

    try {
      const [compRes, netsRes, validRes] = await Promise.all([
        listElectricalComponents(projectPath ?? ''),
        listNets(projectPath ?? ''),
        validateElectrical(projectPath ?? ''),
      ])

      if (seq !== seqRef.current) return

      const components = compRes.data?.components ?? []
      const nets = netsRes.data?.nets ?? []
      const diagnostics = validRes.data?.diagnostics ?? []

      const raw = buildSymbols(components, nets, diagnostics)
      const laid = autoLayout(raw)
      const conns = buildConnections(nets, laid, diagnostics)

      setSymbols(laid)
      setConnections(conns)
      setDiagnosticCount(diagnostics.length)
      setLoading(false)
    } catch (err) {
      if (seq !== seqRef.current) return
      setError(String(err))
      setLoading(false)
    }
  }, [projectPath])

  useEffect(() => { void load() }, [load])

  return { symbols, connections, diagnosticCount, loading, error, showNetLabels, setShowNetLabels, reload: load }
}
