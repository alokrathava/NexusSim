import { useCallback, useEffect, useRef, useState } from 'react'
import { networkTopology, networkPath as daemonNetworkPath } from '@/services/daemon/daemonCommands'
import type { NetworkNode, NetworkInfo, NetworkDiagnostic } from '@/services/daemon/daemonTypes'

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

// ── Daemon data mappers ───────────────────────────────────────────────────────

function kindFromRole(role: string): NodeKind {
  switch (role) {
    case 'router':     return 'router'
    case 'gateway':    return 'router'
    case 'controller': return 'sbc'
    case 'endpoint':   return 'esp32'
    default:           return 'sensor'
  }
}

function mapDaemonNodes(
  daemonNodes: NetworkNode[],
  networks: NetworkInfo[],
): NetNode[] {
  const subnetMap = new Map(networks.map((n) => [n.networkId, n.cidr]))

  // Find router/gateway — anything with role 'router' or 'gateway', or the node
  // whose IP matches a network gateway.
  const gatewayIps = new Set(networks.map((n) => n.gateway))
  const routerNode = daemonNodes.find(
    (n) =>
      n.role === 'router' ||
      n.role === 'gateway' ||
      n.interfaces.some((iface) => gatewayIps.has(iface.ip)),
  )

  return daemonNodes.map((n): NetNode => {
    const iface = n.interfaces[0]
    const subnet = iface ? (subnetMap.get(iface.networkId) ?? '') : ''

    let parentId: string | null = null
    if (routerNode && n.instanceId !== routerNode.instanceId) {
      parentId = routerNode.instanceId
    }

    return {
      id: n.instanceId,
      name: n.instanceId,
      kind: kindFromRole(n.role),
      ip: iface?.ip ?? '',
      subnet,
      parentId,
      status: 'unknown',
      requiredFor: [],
    }
  })
}

function mapDaemonValidations(diagnostics: NetworkDiagnostic[]): NetValidation[] {
  return diagnostics.map((d, i) => ({
    id: d.code ?? String(i),
    severity: d.severity,
    message: d.message,
    nodeIds: [],
  }))
}

// ── Hook ─────────────────────────────────────────────────────────────────────

export interface NetworkTopologyState {
  nodes: NetNode[]
  validations: NetValidation[]
  selectedNodeId: string | null
  setSelectedNodeId: (id: string | null) => void
  selectedNode: NetNode | null
  fromId: string
  setFromId: (id: string) => void
  toId: string
  setToId: (id: string) => void
  pathResult: PathResult | null
  resolvePath: () => void
  loading: boolean
  error: string | null
  reload: () => void
}

export function useNetworkTopology(projectPath: string | null): NetworkTopologyState {
  const [nodes, setNodes] = useState<NetNode[]>([])
  const [validations, setValidations] = useState<NetValidation[]>([])
  const [selectedNodeId, setSelectedNodeId] = useState<string | null>(null)
  const [pathResult, setPathResult] = useState<PathResult | null>(null)
  const [fromId, setFromId] = useState<string>('')
  const [toId, setToId] = useState<string>('')
  const [loading, setLoading] = useState(true)
  const [error, setError] = useState<string | null>(null)
  const seqRef = useRef(0)

  const load = useCallback(async () => {
    const seq = ++seqRef.current
    setLoading(true)
    setError(null)

    try {
      const res = await networkTopology(projectPath ?? '')
      if (seq !== seqRef.current) return

      const data = res.data
      if (!data) {
        setNodes([])
        setValidations([])
        setLoading(false)
        return
      }

      const mapped = mapDaemonNodes(data.nodes, data.networks)
      const diags = mapDaemonValidations(data.validation.diagnostics)

      setNodes(mapped)
      setValidations(diags)

      // Auto-set from/to defaults when nodes arrive
      if (mapped.length >= 2) {
        setFromId((prev) => prev || mapped[0].id)
        setToId((prev) => prev || mapped[1].id)
      }

      setLoading(false)
    } catch (err) {
      if (seq !== seqRef.current) return
      setError(String(err))
      setLoading(false)
    }
  }, [projectPath])

  useEffect(() => { void load() }, [load])

  const selectedNode = nodes.find((n) => n.id === selectedNodeId) ?? null

  const resolvePath = useCallback(() => {
    void (async () => {
      if (!fromId || !toId) return
      const from = nodes.find((n) => n.id === fromId)
      const to = nodes.find((n) => n.id === toId)
      if (!from || !to) return

      // Use daemon if available
      const res = await daemonNetworkPath(projectPath ?? '', fromId, toId)
      if (res.success && res.data) {
        const p = res.data.path
        setPathResult({
          fromId,
          toId,
          hops: p.hops,
          estimatedLatencyMs: p.estimatedLatencyMs,
          reachable: p.reachable,
        })
        return
      }

      // Fallback: simple local BFS estimate
      const hops =
        from.id === to.id
          ? [from.name]
          : from.parentId === to.id || to.parentId === from.id
          ? [from.name, to.name]
          : [from.name, ...(from.parentId ? [from.parentId] : []), to.name]

      setPathResult({
        fromId,
        toId,
        hops,
        estimatedLatencyMs: (from.latencyMs ?? 1) + (to.latencyMs ?? 1) + 2,
        reachable: from.status !== 'down' && to.status !== 'down',
      })
    })()
  }, [nodes, fromId, toId, projectPath])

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
    loading,
    error,
    reload: load,
  }
}
