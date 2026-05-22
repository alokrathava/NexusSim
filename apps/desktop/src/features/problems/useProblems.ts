import { useCallback, useEffect, useRef, useState } from 'react'
import * as cmds from '@/services/daemon/daemonCommands'
import type { Diagnostic, DiagnosticsSummaryData, DiagnosticSeverity } from '@/services/daemon/daemonTypes'

export type ProblemFilter = 'all' | 'error' | 'warning' | 'info' | 'hint'

export interface ProblemsState {
  problems: Diagnostic[]
  summary: DiagnosticsSummaryData | null
  filter: ProblemFilter
  setFilter: (f: ProblemFilter) => void
  search: string
  setSearch: (s: string) => void
  loading: boolean
  error: string | null
  reload: () => void
  clearAll: () => void
  visibleProblems: Diagnostic[]
}

const SEVERITY_ORDER: DiagnosticSeverity[] = ['fatal', 'error', 'warning', 'info', 'hint']

function severityRank(s: DiagnosticSeverity): number {
  return SEVERITY_ORDER.indexOf(s)
}

export function useProblems(projectPath: string | null): ProblemsState {
  const [problems, setProblems] = useState<Diagnostic[]>([])
  const [summary, setSummary] = useState<DiagnosticsSummaryData | null>(null)
  const [filter, setFilter] = useState<ProblemFilter>('all')
  const [search, setSearch] = useState('')
  const [loading, setLoading] = useState(true)
  const [error, setError] = useState<string | null>(null)
  const seqRef = useRef(0)

  const load = useCallback(async () => {
    const seq = ++seqRef.current
    setLoading(true)
    setError(null)
    try {
      const path = projectPath ?? ''
      const [diagRes, sumRes] = await Promise.all([
        cmds.diagnostics(path),
        cmds.diagnosticsSummary(path),
      ])
      if (seq !== seqRef.current) return

      const rawProblems = diagRes.data?.diagnostics ?? []
      const sorted = [...rawProblems].sort(
        (a, b) => severityRank(a.severity) - severityRank(b.severity),
      )
      setProblems(sorted)
      setSummary(sumRes.data ?? null)
      setLoading(false)
    } catch (err) {
      if (seq !== seqRef.current) return
      setError(String(err))
      setLoading(false)
    }
  }, [projectPath])

  useEffect(() => { void load() }, [load])

  const clearAll = useCallback(() => {
    void (async () => {
      await cmds.clearDiagnostics(projectPath ?? '')
      setProblems([])
      setSummary(null)
    })()
  }, [])

  const visibleProblems = problems.filter((p) => {
    if (filter !== 'all' && p.severity !== filter) return false
    if (search) {
      const q = search.toLowerCase()
      return (
        p.message.toLowerCase().includes(q) ||
        (p.category ?? '').toLowerCase().includes(q) ||
        (p.code ?? '').toLowerCase().includes(q) ||
        (p.ruleId ?? '').toLowerCase().includes(q) ||
        (p.sourceEngine ?? '').toLowerCase().includes(q) ||
        (p.affectedItems ?? []).some((a) => a.toLowerCase().includes(q))
      )
    }
    return true
  })

  return {
    problems,
    summary,
    filter,
    setFilter,
    search,
    setSearch,
    loading,
    error,
    reload: load,
    clearAll,
    visibleProblems,
  }
}
