import { useCallback, useEffect, useRef, useState } from 'react'
import {
  powerReport,
  validatePower,
  listElectricalComponents,
} from '@/services/daemon/daemonCommands'
import type {
  PowerReportData,
  PowerDiagnostic,
  PowerSource,
  VoltageRail,
  PowerConsumer,
  PowerAnalysis,
  ElectricalComponentSummary,
} from '@/services/daemon/daemonTypes'

export interface RailUtilization extends VoltageRail {
  typicalCurrentA: number
  peakCurrentA: number
  utilizationPct: number
  peakUtilizationPct: number
  status: 'ok' | 'warning' | 'error'
}

export interface ConsumerRow extends PowerConsumer {
  displayName: string
  typicalPowerW: number
  peakPowerW: number
}

export interface PowerAnalysisState {
  sources: PowerSource[]
  rails: RailUtilization[]
  consumers: ConsumerRow[]
  analysis: PowerAnalysis | null
  diagnostics: PowerDiagnostic[]
  loading: boolean
  error: string | null
  reload: () => void
}

// Map a consumer instance to the lowest-voltage rail it draws from
function voltageForConsumer(instanceId: string, report: PowerReportData): number {
  // heuristic: boards/sensors use 3.3V, servos/motors use 5–12V
  const id = instanceId.toLowerCase()
  if (id.includes('batt')) return 11.1
  if (id.includes('motor') || id.includes('drv')) return 12.0
  if (id.includes('servo')) return 5.0
  if (id.includes('esp') || id.includes('board') || id.includes('rpi')) return 3.3
  return report.rails[0]?.voltage ?? 5.0
}

export function usePowerAnalysis(projectPath: string | null): PowerAnalysisState {
  const [sources, setSources] = useState<PowerSource[]>([])
  const [rails, setRails] = useState<RailUtilization[]>([])
  const [consumers, setConsumers] = useState<ConsumerRow[]>([])
  const [analysis, setAnalysis] = useState<PowerAnalysis | null>(null)
  const [diagnostics, setDiagnostics] = useState<PowerDiagnostic[]>([])
  const [loading, setLoading] = useState(true)
  const [error, setError] = useState<string | null>(null)
  const seqRef = useRef(0)

  const load = useCallback(async () => {
    const seq = ++seqRef.current
    setLoading(true)
    setError(null)

    try {
      const [reportRes, validateRes, compRes] = await Promise.all([
        powerReport(projectPath ?? ''),
        validatePower(projectPath ?? ''),
        listElectricalComponents(projectPath ?? ''),
      ])

      if (seq !== seqRef.current) return

      const report = reportRes.data
      const components: ElectricalComponentSummary[] = compRes.data?.components ?? []
      const nameMap = new Map(components.map((c) => [c.instanceId, c.displayName ?? c.instanceId]))

      if (!report) {
        setError('Power report unavailable')
        setLoading(false)
        return
      }

      // Build per-rail current totals from consumers
      const railConsumers = new Map<string, { typ: number; peak: number }>()
      for (const c of report.consumers) {
        const v = voltageForConsumer(c.instanceId, report)
        const rail = report.rails.find((r) => Math.abs(r.voltage - v) < 0.1) ?? report.rails[0]
        if (!rail) continue
        const existing = railConsumers.get(rail.railId) ?? { typ: 0, peak: 0 }
        existing.typ += c.typicalCurrentA
        existing.peak += c.peakCurrentA
        railConsumers.set(rail.railId, existing)
      }

      const railUtil: RailUtilization[] = report.rails.map((r) => {
        const rc = railConsumers.get(r.railId) ?? { typ: 0, peak: 0 }
        const utilPct = r.maxCurrentA > 0 ? (rc.typ / r.maxCurrentA) * 100 : 0
        const peakPct = r.maxCurrentA > 0 ? (rc.peak / r.maxCurrentA) * 100 : 0
        return {
          ...r,
          typicalCurrentA: rc.typ,
          peakCurrentA: rc.peak,
          utilizationPct: Math.round(utilPct),
          peakUtilizationPct: Math.round(peakPct),
          status: peakPct > 100 ? 'error' : peakPct > 80 ? 'warning' : 'ok',
        }
      })

      const consumerRows: ConsumerRow[] = report.consumers.map((c) => {
        const v = voltageForConsumer(c.instanceId, report)
        return {
          ...c,
          displayName: nameMap.get(c.instanceId) ?? c.instanceId,
          typicalPowerW: parseFloat((c.typicalCurrentA * v).toFixed(3)),
          peakPowerW: parseFloat((c.peakCurrentA * v).toFixed(3)),
        }
      })

      const allDiags: PowerDiagnostic[] = [
        ...(report.diagnostics ?? []),
        ...(validateRes.data?.diagnostics ?? []),
      ]
      // Deduplicate by code
      const seenCodes = new Set<string>()
      const dedupedDiags = allDiags.filter((d) => {
        if (seenCodes.has(d.code)) return false
        seenCodes.add(d.code)
        return true
      })

      setSources(report.sources)
      setRails(railUtil)
      setConsumers(consumerRows.sort((a, b) => b.peakCurrentA - a.peakCurrentA))
      setAnalysis(report.analysis)
      setDiagnostics(dedupedDiags)
      setLoading(false)
    } catch (err) {
      if (seq !== seqRef.current) return
      setError(String(err))
      setLoading(false)
    }
  }, [projectPath])

  useEffect(() => { void load() }, [load])

  return { sources, rails, consumers, analysis, diagnostics, loading, error, reload: load }
}
