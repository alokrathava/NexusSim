import { useCallback, useEffect, useRef, useState } from 'react'
import {
  listElectricalComponents,
  listNets,
  validateElectrical,
} from '@/services/daemon/daemonCommands'
import type { ElectricalDiagnostic, NetSummary } from '@/services/daemon/daemonTypes'
import type { NetType, WireRow, WireStatus } from './types'

function netTypeFrom(raw: string): NetType {
  if (raw === 'power') return 'power'
  if (raw === 'ground') return 'ground'
  return 'signal'
}

function buildRows(
  nets: NetSummary[],
  displayNames: Map<string, string>,
  diagnostics: ElectricalDiagnostic[],
): WireRow[] {
  // Build warning messages by instanceId
  const warnMsg = new Map<string, string>()
  for (const d of diagnostics) {
    if (d.instanceId && !warnMsg.has(d.instanceId)) {
      warnMsg.set(d.instanceId, d.message)
    }
  }

  // Also index warnings by netId
  const netWarn = new Map<string, string>()
  for (const d of diagnostics) {
    if (d.netId && !netWarn.has(d.netId)) {
      netWarn.set(d.netId, d.message)
    }
  }

  const rows: WireRow[] = []

  for (const net of nets) {
    const conns = net.connections
    if (conns.length < 2) continue

    // Anchor first connection as "from", pair with all subsequent
    const anchor = conns[0]
    for (let i = 1; i < conns.length; i++) {
      const target = conns[i]
      const id = `${net.netId}--${anchor.instanceId}.${anchor.pin}--${target.instanceId}.${target.pin}`

      const warning =
        warnMsg.get(anchor.instanceId) ??
        warnMsg.get(target.instanceId) ??
        netWarn.get(net.netId)

      let status: WireStatus = 'ok'
      if (warning) status = 'warning'

      // Check for error-level diagnostics
      const hasError = diagnostics.some(
        (d) =>
          d.severity === 'error' &&
          (d.instanceId === anchor.instanceId ||
            d.instanceId === target.instanceId ||
            d.netId === net.netId),
      )
      if (hasError) status = 'error'

      rows.push({
        id,
        netId: net.netId,
        netName: net.name,
        netType: netTypeFrom(net.type),
        fromInstanceId: anchor.instanceId,
        fromDisplayName: displayNames.get(anchor.instanceId) ?? anchor.instanceId,
        fromPin: anchor.pin,
        toInstanceId: target.instanceId,
        toDisplayName: displayNames.get(target.instanceId) ?? target.instanceId,
        toPin: target.pin,
        status,
        warningMessage: warning,
      })
    }
  }

  return rows
}

export interface WiringDiagramState {
  rows: WireRow[]
  diagnosticCount: number
  loading: boolean
  error: string | null
  reload: () => void
}

export function useWiringDiagram(projectPath: string | null): WiringDiagramState {
  const [rows, setRows] = useState<WireRow[]>([])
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

      const displayNames = new Map(
        components.map((c) => [c.instanceId, c.displayName ?? c.componentId]),
      )

      setRows(buildRows(nets, displayNames, diagnostics))
      setDiagnosticCount(diagnostics.length)
      setLoading(false)
    } catch (err) {
      if (seq !== seqRef.current) return
      setError(String(err))
      setLoading(false)
    }
  }, [projectPath])

  useEffect(() => { void load() }, [load])

  return { rows, diagnosticCount, loading, error, reload: load }
}
