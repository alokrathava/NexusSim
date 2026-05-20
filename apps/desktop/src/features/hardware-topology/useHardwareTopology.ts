import { useCallback, useEffect, useRef, useState } from 'react'
import {
  listElectricalComponents,
  listNets,
  validateElectrical,
} from '@/services/daemon/daemonCommands'
import type { ElectricalDiagnostic, NetSummary } from '@/services/daemon/daemonTypes'
import type { ConnectionStatus, NodeCategory, TopologyEdge, TopologyNode } from './types'

// ── Layout constants ──────────────────────────────────────────────────────────

export const NODE_W = 180
export const NODE_H = 120
const H_GAP = 50
const V_GAP = 70
const LEFT_PAD = 80
const TOP_PAD = 60
const MIN_CANVAS_W = 800

// ── Category helpers ──────────────────────────────────────────────────────────

const CATEGORY_ROW: NodeCategory[] = [
  'Power', 'Board', 'Driver', 'Sensor', 'Actuator',
  'Input', 'Network', 'Display', 'Mechanical', 'Unknown',
]

function categoryFrom(componentId: string): NodeCategory {
  const prefix = componentId.split('.')[0] ?? ''
  switch (prefix) {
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

const COMPONENT_INTERFACES: Record<string, string[]> = {
  'board.esp32.devkit':       ['GPIO', 'UART', 'I2C', 'SPI', 'WiFi', 'BLE'],
  'board.esp32s3.devkit':     ['GPIO', 'UART', 'I2C', 'SPI', 'WiFi', 'BLE'],
  'board.raspberrypi.4b':     ['GPIO', 'USB', 'Ethernet', 'WiFi', 'BLE'],
  'board.arduino.uno':        ['GPIO', 'UART', 'I2C', 'SPI'],
  'sensor.hcsr04.generic':    ['TRIG', 'ECHO'],
  'sensor.dht22.generic':     ['1-Wire'],
  'sensor.mpu6050.generic':   ['I2C'],
  'input.button.generic':     ['GPIO'],
  'actuator.servo.sg90':      ['PWM'],
  'actuator.dcmotor.generic': ['Motor Out'],
  'actuator.stepper.28byj48': ['Step', 'Dir'],
  'output.led.generic':       ['GPIO'],
  'power.battery.lipo-3s':    ['DC Out'],
  'power.battery.lipo-2s':    ['DC Out'],
  'power.regulator.buck':     ['DC In', 'DC Out'],
  'power.bms.generic-3s':     ['DC In', 'DC Out'],
  'driver.motordriver.l298n':  ['IN1–4', 'ENA/B', 'Motor Out'],
  'driver.motordriver.tb6612': ['AIN/BIN', 'PWM', 'Motor Out'],
  'network.wifi.esp8266':     ['UART', 'WiFi'],
  'network.ethernet.enc28j60':['SPI', 'Ethernet'],
  'display.oled.ssd1306':     ['I2C'],
  'display.lcd.16x2':         ['GPIO'],
  'mechanical.fan.5v':        ['DC In'],
}

// ── Auto layout ───────────────────────────────────────────────────────────────

function autoLayout(nodes: Omit<TopologyNode, 'x' | 'y'>[]): TopologyNode[] {
  const groups = new Map<NodeCategory, Omit<TopologyNode, 'x' | 'y'>[]>()
  for (const n of nodes) {
    const list = groups.get(n.category) ?? []
    list.push(n)
    groups.set(n.category, list)
  }

  let maxCols = 1
  for (const [, row] of groups) {
    maxCols = Math.max(maxCols, row.length)
  }
  const canvasW = Math.max(
    MIN_CANVAS_W,
    LEFT_PAD * 2 + maxCols * NODE_W + (maxCols - 1) * H_GAP,
  )

  const result: TopologyNode[] = []
  let rowIdx = 0
  for (const cat of CATEGORY_ROW) {
    const row = groups.get(cat)
    if (!row || row.length === 0) continue
    const rowW = row.length * NODE_W + (row.length - 1) * H_GAP
    const startX = (canvasW - rowW) / 2
    const y = TOP_PAD + rowIdx * (NODE_H + V_GAP)
    row.forEach((n, i) => {
      result.push({ ...n, x: startX + i * (NODE_W + H_GAP), y })
    })
    rowIdx++
  }
  return result
}

// ── Edge derivation ───────────────────────────────────────────────────────────

function deriveEdges(
  nets: NetSummary[],
  diagnostics: ElectricalDiagnostic[],
): TopologyEdge[] {
  const edges: TopologyEdge[] = []
  const seen = new Set<string>()

  const warnedInstances = new Set(diagnostics.map((d) => d.instanceId).filter(Boolean))
  const warnedNets = new Set(diagnostics.map((d) => d.netId).filter(Boolean))

  for (const net of nets) {
    if (net.type === 'ground') continue
    const conns = net.connections
    for (let i = 0; i < conns.length; i++) {
      for (let j = i + 1; j < conns.length; j++) {
        const a = conns[i].instanceId
        const b = conns[j].instanceId
        const key = `${a}--${b}--${net.netId}`
        if (seen.has(key)) continue
        seen.add(key)

        const hasWarning =
          warnedInstances.has(a) ||
          warnedInstances.has(b) ||
          warnedNets.has(net.netId)

        edges.push({
          id: key,
          fromId: a,
          toId: b,
          netType: net.type as TopologyEdge['netType'],
          netName: net.name,
          hasWarning,
        })
      }
    }
  }
  return edges
}

// ── Hook ─────────────────────────────────────────────────────────────────────

export interface HardwareTopologyState {
  nodes: TopologyNode[]
  edges: TopologyEdge[]
  diagnosticCount: number
  loading: boolean
  error: string | null
  reload: () => void
}

export function useHardwareTopology(projectPath: string | null): HardwareTopologyState {
  const [nodes, setNodes] = useState<TopologyNode[]>([])
  const [edges, setEdges] = useState<TopologyEdge[]>([])
  const [diagnosticCount, setDiagnosticCount] = useState(0)
  const [loading, setLoading] = useState(true)
  const [error, setError] = useState<string | null>(null)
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

      const diagByInstance = new Map<string, ElectricalDiagnostic[]>()
      for (const d of diagnostics) {
        if (!d.instanceId) continue
        const list = diagByInstance.get(d.instanceId) ?? []
        list.push(d)
        diagByInstance.set(d.instanceId, list)
      }

      function statusFrom(diags: ElectricalDiagnostic[]): ConnectionStatus {
        if (diags.some((d) => d.severity === 'error')) return 'error'
        if (diags.some((d) => d.severity === 'warning')) return 'warning'
        return 'ok'
      }

      const nodeBase: Omit<TopologyNode, 'x' | 'y'>[] = components.map((c) => {
        const diags = diagByInstance.get(c.instanceId) ?? []
        return {
          instanceId: c.instanceId,
          componentId: c.componentId,
          displayName: c.displayName ?? c.componentId,
          category: categoryFrom(c.componentId),
          interfaces: COMPONENT_INTERFACES[c.componentId] ?? [],
          status: statusFrom(diags),
          diagnosticCount: diags.length,
        }
      })

      setNodes(autoLayout(nodeBase))
      setEdges(deriveEdges(nets, diagnostics))
      setDiagnosticCount(diagnostics.length)
      setLoading(false)
    } catch (err) {
      if (seq !== seqRef.current) return
      setError(String(err))
      setLoading(false)
    }
  }, [projectPath])

  useEffect(() => { void load() }, [load])

  return { nodes, edges, diagnosticCount, loading, error, reload: load }
}
