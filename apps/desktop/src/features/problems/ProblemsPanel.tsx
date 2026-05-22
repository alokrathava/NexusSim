import { clsx } from 'clsx'
import {
  AlertCircle, AlertTriangle, Info, HelpCircle,
  RefreshCw, Trash2, Search, Loader2,
  Lightbulb, ChevronRight,
} from 'lucide-react'
import { useProblems } from './useProblems'
import type { ProblemFilter } from './useProblems'
import type { Diagnostic, DiagnosticSeverity } from '@/services/daemon/daemonTypes'
import { useProjectStore } from '@/stores/project-store'

// ── Severity metadata ──────────────────────────────────────────────────────

const SEV_META: Record<
  DiagnosticSeverity,
  { label: string; color: string; icon: React.ReactNode }
> = {
  fatal:   { label: 'Fatal',   color: 'text-nx-error',   icon: <AlertCircle size={12} /> },
  error:   { label: 'Error',   color: 'text-nx-error',   icon: <AlertCircle size={12} /> },
  warning: { label: 'Warning', color: 'text-nx-warning', icon: <AlertTriangle size={12} /> },
  info:    { label: 'Info',    color: 'text-nx-info',    icon: <Info size={12} /> },
  hint:    { label: 'Hint',    color: 'text-nx-muted',   icon: <HelpCircle size={12} /> },
}

// Map engine name → navigation target hint
const ENGINE_NAV_HINT: Record<string, string> = {
  ElectricalEngine:  'Opens Schematic',
  PowerEngine:       'Opens Power Analysis',
  PhysicalLayoutEngine: 'Opens Physical Layout',
  FirmwareEngine:    'Opens Firmware Editor',
  NetworkEngine:     'Opens Network Topology',
  DiagnosticsEngine: 'Opens Diagnostics',
}

// ── Filter bar ─────────────────────────────────────────────────────────────

interface FilterBarProps {
  filter: ProblemFilter
  setFilter: (f: ProblemFilter) => void
  counts: { all: number; error: number; warning: number; info: number; hint: number }
  search: string
  setSearch: (s: string) => void
  onReload: () => void
  onClear: () => void
  loading: boolean
}

function FilterBar({
  filter, setFilter, counts, search, setSearch, onReload, onClear, loading,
}: FilterBarProps) {
  const tabs: { id: ProblemFilter; label: string; count: number; cls: string }[] = [
    { id: 'all',     label: 'All',      count: counts.all,     cls: 'text-nx-text-2' },
    { id: 'error',   label: 'Errors',   count: counts.error,   cls: 'text-nx-error'  },
    { id: 'warning', label: 'Warnings', count: counts.warning, cls: 'text-nx-warning' },
    { id: 'info',    label: 'Info',     count: counts.info,    cls: 'text-nx-info'   },
    { id: 'hint',    label: 'Hints',    count: counts.hint,    cls: 'text-nx-muted'  },
  ]

  return (
    <div className="flex items-center gap-1 px-2 py-1 border-b border-nx-border shrink-0 bg-nx-bg-2">
      {tabs.map((t) => (
        <button
          key={t.id}
          onClick={() => setFilter(t.id)}
          className={clsx(
            'flex items-center gap-1 px-2 h-6 rounded text-[11px] font-medium transition-colors select-none',
            filter === t.id
              ? 'bg-nx-panel text-nx-text'
              : 'text-nx-muted hover:text-nx-text-2 hover:bg-nx-panel-hov',
          )}
        >
          <span className={filter === t.id ? t.cls : ''}>{t.label}</span>
          {t.count > 0 && (
            <span
              className={clsx(
                'min-w-[16px] h-4 px-1 rounded-full text-[9px] flex items-center justify-center',
                filter === t.id ? t.cls + ' bg-nx-border' : 'text-nx-border bg-nx-border/50',
              )}
            >
              {t.count}
            </span>
          )}
        </button>
      ))}

      <div className="flex-1" />

      {/* Search */}
      <div className="relative flex items-center">
        <Search size={10} className="absolute left-2 text-nx-muted pointer-events-none" />
        <input
          type="text"
          placeholder="Filter problems…"
          value={search}
          onChange={(e) => setSearch(e.target.value)}
          className="h-6 pl-6 pr-2 rounded border border-nx-border bg-nx-bg text-[11px] text-nx-text-2 placeholder-nx-muted focus:outline-none focus:border-nx-blue w-40"
        />
      </div>

      <button
        onClick={onReload}
        title="Reload diagnostics"
        className="w-6 h-6 flex items-center justify-center rounded text-nx-muted hover:text-nx-text-2 hover:bg-nx-panel-hov ml-1"
      >
        {loading ? <Loader2 size={11} className="animate-spin" /> : <RefreshCw size={11} />}
      </button>

      <button
        onClick={onClear}
        title="Clear all diagnostics"
        className="w-6 h-6 flex items-center justify-center rounded text-nx-muted hover:text-nx-error hover:bg-nx-error/10 transition-colors"
      >
        <Trash2 size={11} />
      </button>
    </div>
  )
}

// ── Problem row ────────────────────────────────────────────────────────────

function ProblemRow({ problem }: { problem: Diagnostic }) {
  const meta = SEV_META[problem.severity]
  const navHint = problem.sourceEngine ? ENGINE_NAV_HINT[problem.sourceEngine] : null

  return (
    <div
      className={clsx(
        'group flex gap-0 border-b border-nx-border/50 hover:bg-nx-panel-hov cursor-pointer',
        'text-[11px] transition-colors',
      )}
      title={navHint ?? undefined}
    >
      {/* Severity */}
      <div className={clsx('flex items-center justify-center w-10 shrink-0 py-2', meta.color)}>
        {meta.icon}
      </div>

      {/* Main content */}
      <div className="flex-1 min-w-0 py-2 pr-3">
        <div className="flex items-start gap-2">
          <div className="flex-1 min-w-0">
            {/* Source + code */}
            <div className="flex items-center gap-1.5 mb-0.5 flex-wrap">
              {problem.sourceEngine && (
                <span className="text-[9px] uppercase tracking-wide font-semibold text-nx-muted">
                  {problem.sourceEngine.replace('Engine', '')}
                </span>
              )}
              {problem.category && (
                <span className="text-[9px] uppercase tracking-wide text-nx-border">
                  {problem.category}
                </span>
              )}
              {(problem.code ?? problem.ruleId) && (
                <span className="font-mono text-[9px] text-nx-muted">
                  {problem.code ?? problem.ruleId}
                </span>
              )}
            </div>

            {/* Message */}
            <p className="text-xs text-nx-text leading-snug">{problem.message}</p>

            {/* Reason */}
            {problem.reason && (
              <p className="text-[10px] text-nx-muted mt-0.5 leading-snug">{problem.reason}</p>
            )}

            {/* Suggested fix */}
            {problem.suggestedFix && (
              <div className="flex items-start gap-1 mt-1">
                <Lightbulb size={10} className="text-nx-blue mt-0.5 shrink-0" />
                <p className="text-[10px] text-nx-blue leading-snug">{problem.suggestedFix}</p>
              </div>
            )}

            {/* Affected items */}
            {problem.affectedItems && problem.affectedItems.length > 0 && (
              <div className="flex flex-wrap gap-1 mt-1">
                {problem.affectedItems.map((item) => (
                  <span
                    key={item}
                    className="font-mono text-[9px] bg-nx-border/40 text-nx-text-2 px-1.5 py-0.5 rounded"
                  >
                    {item}
                  </span>
                ))}
              </div>
            )}
          </div>

          {/* Navigation hint */}
          {navHint && (
            <div className="shrink-0 flex items-center gap-1 text-[9px] text-nx-muted/0 group-hover:text-nx-muted/70 transition-colors mt-0.5">
              <span>{navHint}</span>
              <ChevronRight size={9} />
            </div>
          )}
        </div>
      </div>
    </div>
  )
}

// ── Main panel ─────────────────────────────────────────────────────────────

export function ProblemsPanel() {
  const activeProjectPath = useProjectStore((s) => s.activeProjectPath)
  const {
    summary, filter, setFilter, search, setSearch,
    loading, error, reload, clearAll, visibleProblems, problems,
  } = useProblems(activeProjectPath)

  const counts = {
    all:     problems.length,
    error:   problems.filter((p) => p.severity === 'error' || p.severity === 'fatal').length,
    warning: problems.filter((p) => p.severity === 'warning').length,
    info:    problems.filter((p) => p.severity === 'info').length,
    hint:    problems.filter((p) => p.severity === 'hint').length,
  }

  return (
    <div className="flex flex-col h-full overflow-hidden">
      <FilterBar
        filter={filter}
        setFilter={setFilter}
        counts={counts}
        search={search}
        setSearch={setSearch}
        onReload={reload}
        onClear={clearAll}
        loading={loading}
      />

      {/* Column headers */}
      <div className="flex items-center bg-nx-panel border-b border-nx-border shrink-0 text-[10px] font-semibold text-nx-muted uppercase tracking-wide">
        <div className="w-10 shrink-0 text-center">Sev</div>
        <div className="flex-1 py-1 pr-3">Message / Reason / Fix</div>
      </div>

      {/* Content */}
      <div className="flex-1 overflow-y-auto">
        {loading && (
          <div className="flex items-center justify-center h-full text-nx-muted gap-2">
            <Loader2 size={14} className="animate-spin" />
            <span className="text-xs">Loading diagnostics…</span>
          </div>
        )}

        {!loading && error && (
          <div className="flex items-center justify-center h-full gap-2 text-nx-error text-xs">
            <AlertCircle size={14} />
            <span>{error}</span>
          </div>
        )}

        {!loading && !error && visibleProblems.length === 0 && (
          <div className="flex flex-col items-center justify-center h-full text-nx-muted gap-2">
            <AlertCircle size={20} className="text-nx-border" />
            <p className="text-xs">
              {search || filter !== 'all'
                ? 'No matching problems.'
                : 'No problems detected.'}
            </p>
          </div>
        )}

        {!loading && !error && visibleProblems.map((p, i) => (
          <ProblemRow key={p.id ?? i} problem={p} />
        ))}
      </div>

      {/* Summary footer */}
      {!loading && summary && (
        <div className="flex items-center gap-3 px-3 h-6 border-t border-nx-border shrink-0 bg-nx-panel text-[10px]">
          <span className="text-nx-muted">
            {summary.total} problem{summary.total !== 1 ? 's' : ''}
          </span>
          {summary.errors > 0 && (
            <span className="text-nx-error flex items-center gap-1">
              <AlertCircle size={9} /> {summary.errors}
            </span>
          )}
          {summary.warnings > 0 && (
            <span className="text-nx-warning flex items-center gap-1">
              <AlertTriangle size={9} /> {summary.warnings}
            </span>
          )}
          {summary.infos > 0 && (
            <span className="text-nx-info flex items-center gap-1">
              <Info size={9} /> {summary.infos}
            </span>
          )}
          {summary.hasBlockers && (
            <span className="text-nx-error font-semibold ml-1">· Has blockers</span>
          )}
          <div className="flex-1" />
          <span className="text-nx-muted opacity-50">
            Diagnostics from C++ DiagnosticsEngine
          </span>
        </div>
      )}
    </div>
  )
}
