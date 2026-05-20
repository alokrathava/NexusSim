import { useState, useCallback } from 'react'

export type NodeKind = 'router' | 'ap' | 'esp32' | 'sbc' | 'camera' | 'sensor' | 'pc'
export type NodeStatus = 'up' | 'down' | 'unknown'

export interface NetNode {
  id: string
  name: string
  kind: NodeKind
  ip: string
  subnet: string
  parentId: string | null
  latencyMs?: number
  status: NodeStatus
  requiredFor: string[]
}

export interface NetValidation {
  id: string
  severity: 'error' | 'warning' | 'info'
  message: string
  nodeIds: string[]
}

export interface PathResult {
  fromId: string
  toId: string
  hops: string[]
  estimatedLatencyMs: number
  reachable: boolean
}

const MOCK_NODES: NetNode[] = [
  {
    id: 'router-1',
    name: 'Main Router / AP',
    kind: 'router',
    ip: '192.168.10.1',
    subnet: '192.168.10.0/24',
    parentId: null,
    status: 'up',
    requiredFor: ['ESP32 OTA', 'SBC SSH'],
  },
  {
    id: 'esp32-1',
    name: 'ESP32 DevKit',
    kind: 'esp32',
    ip: '192.168.10.2',
    subnet: '192.168.10.0/24',
    parentId: 'router-1',
    latencyMs: 5,
    status: 'up',
    requiredFor: ['Sensor telemetry'],
  },
  {
    id: 'sbc-1',
    name: 'Raspberry Pi 4',
    kind: 'sbc',
    ip: '192.168.10.3',
    subnet: '192.168.10.0/24',
    parentId: 'router-1',
    latencyMs: 2,
    status: 'up',
    requiredFor: ['Vision pipeline', 'Robot control'],
  },
  {
    id: 'camera-1',
    name: 'IP Camera',
    kind: 'camera',
    ip: '192.168.10.4',
    subnet: '192.168.10.0/24',
    parentId: 'router-1',
    latencyMs: 8,
    status: 'up',
    requiredFor: ['Vision input'],
  },
  {
    id: 'sensor-1',
    name: 'Remote Sensor Node',
    kind: 'sensor',
    ip: '192.168.10.5',
    subnet: '192.168.10.0/24',
    parentId: 'esp32-1',
    latencyMs: 12,
    status: 'unknown',
    requiredFor: [],
  },
]

const MOCK_VALIDATIONS: NetValidation[] = [
  {
    id: 'v1',
    severity: 'warning',
    message:
      'Remote Sensor Node (192.168.10.5) has unknown status — verify physical network connection.',
    nodeIds: ['sensor-1'],
  },
  {
    id: 'v2',
    severity: 'info',
    message: 'All core nodes (ESP32, SBC, Camera) are reachable from the router.',
    nodeIds: ['router-1', 'esp32-1', 'sbc-1', 'camera-1'],
  },
]

export function useNetworkTopology() {
  const [nodes] = useState<NetNode[]>(MOCK_NODES)
  const [validations] = useState<NetValidation[]>(MOCK_VALIDATIONS)
  const [selectedNodeId, setSelectedNodeId] = useState<string | null>(null)
  const [pathResult, setPathResult] = useState<PathResult | null>(null)
  const [fromId, setFromId] = useState<string>('esp32-1')
  const [toId, setToId] = useState<string>('sbc-1')

  const selectedNode = nodes.find((n) => n.id === selectedNodeId) ?? null

  const resolvePath = useCallback(() => {
    const from = nodes.find((n) => n.id === fromId)
    const to = nodes.find((n) => n.id === toId)
    if (!from || !to) return

    const hops =
      from.id === to.id
        ? [from.name]
        : from.parentId === to.id || to.parentId === from.id
        ? [from.name, to.name]
        : [from.name, 'Main Router / AP', to.name]

    const latency = (from.latencyMs ?? 1) + (to.latencyMs ?? 1) + 2
    setPathResult({
      fromId,
      toId,
      hops,
      estimatedLatencyMs: latency,
      reachable: from.status !== 'down' && to.status !== 'down',
    })
  }, [nodes, fromId, toId])

  return {
    nodes,
    validations,
    selectedNodeId,
    setSelectedNodeId,
    selectedNode,
    fromId,
    setFromId,
    toId,
    setToId,
    pathResult,
    resolvePath,
  }
}
