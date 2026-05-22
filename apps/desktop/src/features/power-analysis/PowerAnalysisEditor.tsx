import {
  RefreshCw, AlertCircle, AlertTriangle, CheckCircle2, Loader2,
  Zap, Battery, Clock, Lightbulb,
} from 'lucide-react'
import { clsx } from 'clsx'
import { usePowerAnalysis } from './usePowerAnalysis'
import type { RailUtilization, ConsumerRow } from './usePowerAnalysis'
import type { PowerSource, PowerDiagnostic } from '@/services/daemon/daemonTypes'
import { useProjectStore } from '@/stores/project-store'

// ── Source card ───────────────────────────────────────────────────────────────

function SourceCard({ source }: { source: PowerSource }) {
  return (
    <div className="rounded border border-nx-border bg-nx-bg-2 p-3 flex flex-col gap-1">
      <div className="flex items-center gap-1.5 text-xs font-semibold text-nx-text-2">
        <Battery size={12} className="text-nx-warning" />
        {source.instanceId}
      </div>
      <div className="flex gap-4 text-[11px] text-nx-muted mt-1">
        <span>
          <span className="text-nx-text font-mono text-sm">{source.nominalVoltageV}V</span>
          <span className="ml-1">nominal</span>
        </span>
        {source.capacityMah != null && (
          <span>
            <span className="text-nx-text font-mono text-sm">{source.capacityMah}</span>
            <span className="ml-1">mAh</span>
          </span>
        )}
        {source.maxDischargeCurrentA != null && (
          <span>
            <span className="text-nx-text font-mono text-sm">{source.maxDischargeCurrentA}A</span>
            <span className="ml-1">max</span>
          </span>
        )}
      </div>
    </div>
  )
}

// ── Rail card ─────────────────────────────────────────────────────────────────

function RailCard({ rail }: { rail: RailUtilization }) {
  const statusColor =
    rail.status === 'error'   ? 'text-nx-error'   :
    rail.status === 'warning' ? 'text-nx-warning'  : 'text-nx-success'

  const barColor =
    rail.status === 'error'   ? 'bg-nx-error'   :
    rail.status === 'warning' ? 'bg-nx-warning'  : 'bg-nx-success'

  const label =
    rail.status === 'error'   ? 'Overloaded' :
    rail.status === 'warning' ? 'Near limit'  : 'OK'

  return (
    <div className="rounded border border-nx-border bg-nx-bg-2 p-3">
      <div className="flex items-center justify-between mb-2">
        <span className="text-xs font-semibold text-nx-text-2 font-mono">
          {rail.voltage}V Rail
        </span>
        <span className={clsx('text-[10px] font-semibold', statusColor)}>{label}</span>
      </div>

      {/* Current gauge */}
      <div className="mb-1.5">
        <div className="flex justify-between text-[10px] text-nx-muted mb-0.5">
          <span>Peak draw</span>
          <span>
            <span className="text-nx-text font-mono">{rail.peakCurrentA.toFixed(2)}A</span>
            {' / '}
            <span>{rail.maxCurrentA}A</span>
          </span>
        </div>
        <div className="h-1.5 rounded-full bg-nx-border overflow-hidden">
          <div
            className={clsx('h-full rounded-full transition-all', barColor)}
            style={{ width: `${Math.min(100, rail.peakUtilizationPct)}%` }}
          />
        </div>
        <div className="text-[9px] text-nx-muted mt-0.5">
          {rail.peakUtilizationPct}% utilization (peak)
        </div>
      </div>

      <div className="flex gap-3 text-[10px] text-nx-muted">
        <span>Typical: <span className="text-nx-text font-mono">{rail.typicalCurrentA.toFixed(2)}A</span></span>
        <span>Capacity: <span className="text-nx-text font-mono">{rail.maxCurrentA}A</span></span>
      </div>
    </div>
  )
}

// ── Consumer table ────────────────────────────────────────────────────────────

function ConsumerTable({ consumers }: { consumers: ConsumerRow[] }) {
  const totalTyp = consumers.reduce((s, c) => s + c.typicalCurrentA, 0)
  const totalPeak = consumers.reduce((s, c) => s + c.peakCurrentA, 0)

  return (
    <div className="rounded border border-nx-border bg-nx-bg-2 overflow-hidden">
      <div className="flex items-center gap-2 px-3 py-2 border-b border-nx-border bg-nx-panel">
        <Zap size={11} className="text-nx-muted" />
        <span className="text-xs font-semibold text-nx-text-2">Power Consumers</span>
        <span className="ml-auto text-[10px] text-nx-muted">{consumers.length} component{consumers.length !== 1 ? 's' : ''}</span>
      </div>
      <table className="w-full text-[11px]">
        <thead>
          <tr className="border-b border-nx-border bg-nx-panel">
            <th className="px-3 py-1.5 text-left text-nx-muted font-medium">Component</th>
            <th className="px-3 py-1.5 text-right text-nx-muted font-medium">Typical (A)</th>
            <th className="px-3 py-1.5 text-right text-nx-muted font-medium">Peak (A)</th>
            <th className="px-3 py-1.5 text-right text-nx-muted font-medium">Peak (W)</th>
          </tr>
        </thead>
        <tbody>
          {consumers.map((c) => (
            <tr key={c.instanceId} className="border-b border-nx-border hover:bg-nx-panel-hov">
              <td className="px-3 py-1.5 text-nx-text-2">{c.displayName}</td>
              <td className="px-3 py-1.5 text-right font-mono text-nx-text">{c.typicalCurrentA.toFixed(3)}</td>
              <td className="px-3 py-1.5 text-right font-mono text-nx-text">{c.peakCurrentA.toFixed(3)}</td>
              <td className="px-3 py-1.5 text-right font-mono text-nx-text">{c.peakPowerW.toFixed(2)}</td>
            </tr>
          ))}
          {/* Totals */}
          <tr className="bg-nx-panel border-t border-nx-border font-semibold">
            <td className="px-3 py-1.5 text-nx-muted">Total</td>
            <td className="px-3 py-1.5 text-right font-mono text-nx-text-2">{totalTyp.toFixed(3)}</td>
            <td className="px-3 py-1.5 text-right font-mono text-nx-text-2">{totalPeak.toFixed(3)}</td>
            <td className="px-3 py-1.5 text-right font-mono text-nx-text-2">—</td>
          </tr>
        </tbody>
      </table>
    </div>
  )
}

// ── Diagnostic card ───────────────────────────────────────────────────────────

function DiagCard({ diag }: { diag: PowerDiagnostic }) {
  const isError = diag.severity === 'error'
  return (
    <div
      className={clsx(
        'rounded border p-3 flex flex-col gap-1',
        isError ? 'border-nx-error bg-nx-error bg-opacity-5' : 'border-nx-warning bg-nx-warning bg-opacity-5',
      )}
    >
      <div className="flex items-start gap-1.5">
        {isError
          ? <AlertCircle size={12} className="text-nx-error mt-0.5 shrink-0" />
          : <AlertTriangle size={12} className="text-nx-warning mt-0.5 shrink-0" />
        }
        <p className={clsx('text-xs font-medium', isError ? 'text-nx-error' : 'text-nx-warning')}>
          {diag.message}
        </p>
      </div>
      {diag.reason && (
        <p className="text-[11px] text-nx-muted ml-[18px]">{diag.reason}</p>
      )}
      {diag.suggestedFix && (
        <div className="flex items-start gap-1 ml-[18px]">
          <Lightbulb size={10} className="text-nx-blue mt-0.5 shrink-0" />
          <p className="text-[11px] text-nx-blue">{diag.suggestedFix}</p>
        </div>
      )}
    </div>
  )
}

// ── Main editor ───────────────────────────────────────────────────────────────

export function PowerAnalysisEditor() {
  const activeProjectPath = useProjectStore((s) => s.activeProjectPath)
  const { sources, rails, consumers, analysis, diagnostics, loading, error, reload } =
    usePowerAnalysis(activeProjectPath)

  const errorCount = diagnostics.filter((d) => d.severity === 'error').length
  const warnCount  = diagnostics.filter((d) => d.severity === 'warning').length

  return (
    <div className="flex-1 flex flex-col min-h-0 bg-nx-bg">
      {/* Toolbar */}
      <div className="flex items-center gap-1.5 px-3 h-10 border-b border-nx-border shrink-0 bg-nx-panel">
        <Zap size={12} className="text-nx-warning" />
        <span className="text-xs font-semibold text-nx-text-2">Power Analysis</span>

        <div className="w-px h-4 bg-nx-border mx-1" />

        <button
          onClick={() => void reload()}
          title="Refresh power data"
          className="p-1.5 rounded hover:bg-nx-border text-nx-muted hover:text-nx-text-2 transition-colors"
        >
          <RefreshCw size={12} />
        </button>

        <div className="flex-1" />

        {loading && (
          <span className="flex items-center gap-1 text-xs text-nx-muted">
            <Loader2 size={11} className="animate-spin" /> Analyzing…
          </span>
        )}
        {!loading && error == null && diagnostics.length === 0 && (
          <span className="flex items-center gap-1 text-xs text-nx-success">
            <CheckCircle2 size={11} /> No power issues
          </span>
        )}
        {!loading && error == null && errorCount > 0 && (
          <span className="flex items-center gap-1 text-xs text-nx-error">
            <AlertCircle size={11} />
            {errorCount} error{errorCount !== 1 ? 's' : ''}
          </span>
        )}
        {!loading && error == null && warnCount > 0 && (
          <span className="flex items-center gap-1 text-xs text-nx-warning ml-2">
            <AlertTriangle size={11} />
            {warnCount} warning{warnCount !== 1 ? 's' : ''}
          </span>
        )}
      </div>

      {/* Loading */}
      {loading && (
        <div className="flex-1 flex items-center justify-center text-nx-muted">
          <Loader2 size={20} className="animate-spin mr-2" />
          <span className="text-sm">Loading power data…</span>
        </div>
      )}

      {/* Error */}
      {!loading && error != null && (
        <div className="flex-1 flex items-center justify-center">
          <div className="text-center">
            <AlertCircle size={24} className="text-nx-error mx-auto mb-2" />
            <p className="text-sm text-nx-text-2">{error}</p>
            <button onClick={() => void reload()} className="mt-2 text-xs text-nx-blue hover:underline">
              Retry
            </button>
          </div>
        </div>
      )}

      {/* Main content */}
      {!loading && error == null && (
        <div className="flex-1 overflow-auto p-4 flex flex-col gap-4">

          {/* Top row: sources + runtime */}
          <div className="flex gap-4 flex-wrap">
            {/* Power Sources */}
            <div className="flex-1 min-w-48">
              <h3 className="text-[10px] font-semibold text-nx-muted uppercase tracking-wider mb-2">
                Power Sources
              </h3>
              <div className="flex flex-col gap-2">
                {sources.length === 0 && (
                  <p className="text-[11px] text-nx-muted italic">No power sources detected</p>
                )}
                {sources.map((s) => <SourceCard key={s.instanceId} source={s} />)}
              </div>
            </div>

            {/* Runtime estimate */}
            {analysis != null && (
              <div className="flex-none w-48">
                <h3 className="text-[10px] font-semibold text-nx-muted uppercase tracking-wider mb-2">
                  Battery Runtime
                </h3>
                <div className="rounded border border-nx-border bg-nx-bg-2 p-3 flex flex-col gap-2">
                  <div className="flex items-center gap-1.5">
                    <Clock size={12} className="text-nx-blue" />
                    <span className="text-xs text-nx-text-2">Estimated Runtime</span>
                  </div>
                  <div className="flex items-baseline gap-1">
                    <span className="text-3xl font-bold font-mono text-nx-text">
                      {analysis.estimatedRuntimeMinutes}
                    </span>
                    <span className="text-sm text-nx-muted">min</span>
                  </div>
                  <div className="text-[10px] text-nx-muted">
                    Typical: <span className="font-mono text-nx-text">{(analysis.typicalCurrentA * 1000).toFixed(0)} mA</span>
                  </div>
                  <div className="text-[10px] text-nx-muted">
                    Peak: <span className="font-mono text-nx-text">{(analysis.peakCurrentA * 1000).toFixed(0)} mA</span>
                  </div>
                </div>
              </div>
            )}
          </div>

          {/* Voltage Rails */}
          {rails.length > 0 && (
            <div>
              <h3 className="text-[10px] font-semibold text-nx-muted uppercase tracking-wider mb-2">
                Voltage Rails
              </h3>
              <div className="grid grid-cols-2 gap-3">
                {rails.map((r) => <RailCard key={r.railId} rail={r} />)}
              </div>
            </div>
          )}

          {/* Consumers */}
          {consumers.length > 0 && <ConsumerTable consumers={consumers} />}

          {/* Diagnostics */}
          {diagnostics.length > 0 && (
            <div>
              <h3 className="text-[10px] font-semibold text-nx-muted uppercase tracking-wider mb-2">
                Power Warnings &amp; Diagnostics
              </h3>
              <div className="flex flex-col gap-2">
                {diagnostics.map((d, i) => <DiagCard key={i} diag={d} />)}
              </div>
            </div>
          )}

          {/* All clear */}
          {diagnostics.length === 0 && sources.length > 0 && (
            <div className="flex items-center gap-2 text-nx-success text-sm">
              <CheckCircle2 size={14} />
              <span>No power issues detected.</span>
            </div>
          )}
        </div>
      )}

      {/* Status bar */}
      {!loading && error == null && (
        <div className="flex items-center gap-4 px-3 h-7 border-t border-nx-border shrink-0 bg-nx-panel text-[10px]">
          <span className="text-nx-muted">
            {sources.length} source{sources.length !== 1 ? 's' : ''} ·{' '}
            {rails.length} rail{rails.length !== 1 ? 's' : ''} ·{' '}
            {consumers.length} consumer{consumers.length !== 1 ? 's' : ''}
          </span>
          <div className="flex-1" />
          <span className="text-nx-muted opacity-50">
            Power data from C++ PowerEngine
          </span>
        </div>
      )}
    </div>
  )
}
