import {
  RefreshCw, AlertCircle, AlertTriangle, Info,
  CheckCircle2, Lightbulb, Loader2, Layers,
} from 'lucide-react'
import { clsx } from 'clsx'
import { LAYERS } from './types'
import type { LayerId, PhysicalPlacement, ValidationMarker, CenterOfGravity } from './types'
import { usePhysicalLayout } from './usePhysicalLayout'
import { PhysicalLayoutCanvas } from './PhysicalLayoutCanvas'
import { useProjectStore } from '@/stores/project-store'

// ── Validation marker sidebar ─────────────────────────────────────────────────

function MarkerCard({
  placement,
  marker,
}: {
  placement: PhysicalPlacement
  marker: ValidationMarker
}) {
  const icon =
    marker.severity === 'error'   ? <AlertCircle size={12} className="text-nx-error shrink-0 mt-0.5" /> :
    marker.severity === 'warning' ? <AlertTriangle size={12} className="text-nx-warning shrink-0 mt-0.5" /> :
                                    <Info size={12} className="text-nx-info shrink-0 mt-0.5" />

  return (
    <div
      className={clsx(
        'rounded border p-2.5 text-[11px] flex flex-col gap-1',
        marker.severity === 'error'   ? 'border-nx-error bg-nx-error bg-opacity-5' :
        marker.severity === 'warning' ? 'border-nx-warning bg-nx-warning bg-opacity-5' :
                                        'border-nx-info bg-nx-info bg-opacity-5',
      )}
    >
      <div className="flex items-start gap-1.5">
        {icon}
        <div className="flex flex-col gap-0.5">
          <span className="font-medium text-nx-text-2">{placement.displayName}</span>
          <span className="text-nx-muted">{marker.message}</span>
        </div>
      </div>
      {marker.suggestedFix && (
        <div className="flex items-start gap-1 ml-[18px]">
          <Lightbulb size={10} className="text-nx-blue mt-0.5 shrink-0" />
          <span className="text-nx-blue">{marker.suggestedFix}</span>
        </div>
      )}
    </div>
  )
}

// ── Legend item ───────────────────────────────────────────────────────────────

function LegendDot({ color, label }: { color: string; label: string }) {
  return (
    <span className="flex items-center gap-1 text-[10px] text-nx-muted">
      <span className="inline-block w-2.5 h-2.5 rounded-sm" style={{ background: color }} />
      {label}
    </span>
  )
}

// ── Main editor ───────────────────────────────────────────────────────────────

export function PhysicalLayoutEditor() {
  const activeProjectPath = useProjectStore((s) => s.activeProjectPath)
  const { placements, cog, activeLayer, setActiveLayer, loadState, reload } =
    usePhysicalLayout(activeProjectPath)

  const layerDef = LAYERS.find((l) => l.id === activeLayer)!
  const visible = placements.filter((p) => p.layer === activeLayer)

  const markers = visible
    .filter((p): p is PhysicalPlacement & { marker: ValidationMarker } => p.marker != null)

  const errorCount   = markers.filter((m) => m.marker.severity === 'error').length
  const warningCount = markers.filter((m) => m.marker.severity === 'warning').length

  return (
    <div className="flex-1 flex flex-col min-h-0 bg-nx-bg">
      {/* Toolbar */}
      <div className="flex items-center gap-1.5 px-3 h-10 border-b border-nx-border shrink-0 bg-nx-panel">
        <span className="text-xs font-semibold text-nx-text-2">Physical Layout</span>

        <div className="w-px h-4 bg-nx-border mx-1" />

        <button
          title="Refresh"
          onClick={reload}
          className="p-1.5 rounded hover:bg-nx-border text-nx-muted hover:text-nx-text-2 transition-colors"
        >
          <RefreshCw size={12} />
        </button>

        <div className="flex-1" />

        {/* Issue counts — only shown when data is loaded */}
        {loadState.status === 'loaded' && (
          <>
            {errorCount > 0 && (
              <span className="flex items-center gap-1 text-xs text-nx-error">
                <AlertCircle size={11} />
                {errorCount} error{errorCount !== 1 ? 's' : ''}
              </span>
            )}
            {warningCount > 0 && (
              <span className="flex items-center gap-1 text-xs text-nx-warning ml-2">
                <AlertTriangle size={11} />
                {warningCount} warning{warningCount !== 1 ? 's' : ''}
              </span>
            )}
            {markers.length === 0 && visible.length > 0 && (
              <span className="flex items-center gap-1 text-xs text-nx-success">
                <CheckCircle2 size={11} /> Layer OK
              </span>
            )}
            <span className="text-[10px] text-nx-muted ml-2">
              {visible.length} component{visible.length !== 1 ? 's' : ''}
            </span>
          </>
        )}
      </div>

      {/* Loading state */}
      {loadState.status === 'loading' && (
        <div className="flex-1 flex items-center justify-center text-nx-muted gap-2">
          <Loader2 size={14} className="animate-spin" />
          <span className="text-xs">Loading physical layout…</span>
        </div>
      )}

      {/* Error state */}
      {loadState.status === 'error' && (
        <div className="flex-1 flex flex-col items-center justify-center text-nx-error gap-2">
          <AlertCircle size={20} />
          <span className="text-xs">{loadState.message}</span>
          <button onClick={reload} className="text-xs text-nx-blue hover:underline">Retry</button>
        </div>
      )}

      {/* No project / pending daemon state */}
      {(loadState.status === 'no-project' || loadState.status === 'pending-daemon') && (
        <div className="flex-1 flex flex-col items-center justify-center text-nx-muted gap-3">
          <Layers size={28} className="text-nx-border" />
          <div className="text-center max-w-xs">
            <p className="text-sm font-medium">Physical layout not configured</p>
            <p className="text-xs mt-1 text-nx-muted">
              {loadState.status === 'no-project'
                ? 'Open a project to view its physical layout.'
                : 'No physical-layout.json found. Physical layout data will come from the C++ PhysicalLayoutEngine once it exports JSON.'}
            </p>
          </div>
        </div>
      )}

      {/* Empty state */}
      {loadState.status === 'empty' && (
        <div className="flex-1 flex flex-col items-center justify-center text-nx-muted gap-3">
          <Layers size={28} className="text-nx-border" />
          <div className="text-center">
            <p className="text-sm font-medium">No component placements</p>
            <p className="text-xs mt-1 text-nx-muted">
              {loadState.message}
            </p>
          </div>
        </div>
      )}

      {/* Loaded state — full UI */}
      {loadState.status === 'loaded' && (
        <>
          {/* Layer selector */}
          <div className="flex items-center gap-0 border-b border-nx-border bg-nx-bg-2 shrink-0 px-2 overflow-x-auto">
            {LAYERS.map((layer) => {
              const count = placements.filter((p) => p.layer === layer.id).length
              const active = layer.id === activeLayer
              const hasIssue = placements
                .filter((p) => p.layer === layer.id)
                .some((p) => p.marker?.severity === 'error' || p.marker?.severity === 'warning')
              return (
                <button
                  key={layer.id}
                  onClick={() => setActiveLayer(layer.id as LayerId)}
                  className={clsx(
                    'flex items-center gap-1.5 px-3 h-8 text-xs shrink-0 border-b-2 transition-colors',
                    active
                      ? 'border-nx-blue text-nx-text-2'
                      : 'border-transparent text-nx-muted hover:text-nx-text-2 hover:bg-nx-panel-hov',
                  )}
                >
                  <span>{layer.label}</span>
                  <span className={clsx(
                    'text-[9px] rounded px-1',
                    count === 0 ? 'text-nx-border' :
                    hasIssue    ? 'text-nx-warning' : 'text-nx-muted',
                  )}>
                    {count}
                  </span>
                </button>
              )
            })}
          </div>

          {/* Main area: canvas + sidebar */}
          <div className="flex-1 flex min-h-0">
            {/* Canvas */}
            <div className="flex-1 min-w-0 overflow-hidden p-2">
              <PhysicalLayoutCanvas
                placements={placements}
                cog={cog ?? ({ x: 50, y: 50, quality: 'warning', message: 'No placements.' } satisfies CenterOfGravity)}
                activeLayer={activeLayer}
              />
            </div>

            {/* Sidebar: markers + CoG */}
            <div className="w-64 border-l border-nx-border bg-nx-bg-2 flex flex-col min-h-0">
              {/* Layer description */}
              <div className="px-3 py-2 border-b border-nx-border">
                <p className="text-[10px] font-semibold text-nx-muted uppercase tracking-wider">
                  {layerDef.label}
                </p>
                <p className="text-[10px] text-nx-muted mt-0.5 leading-relaxed">
                  {layerDef.description}
                </p>
              </div>

              {/* Validation markers */}
              <div className="flex-1 overflow-auto p-2 flex flex-col gap-2">
                {markers.length === 0 && visible.length > 0 && (
                  <div className="flex items-center gap-1.5 text-[11px] text-nx-success mt-2">
                    <CheckCircle2 size={12} />
                    No placement issues on this layer.
                  </div>
                )}
                {visible.length === 0 && (
                  <p className="text-[11px] text-nx-muted italic mt-2">
                    No components on this layer.
                  </p>
                )}
                {markers.map((m) => (
                  <MarkerCard key={m.instanceId} placement={m} marker={m.marker} />
                ))}
              </div>

              {/* CoG info (base layer only) */}
              {activeLayer === 'base' && cog && (
                <div className="border-t border-nx-border px-3 py-2">
                  <p className="text-[10px] font-semibold text-nx-muted uppercase tracking-wider mb-1">
                    Center of Gravity
                  </p>
                  <div className={clsx(
                    'text-[11px] flex items-start gap-1',
                    cog.quality === 'good' ? 'text-nx-success' :
                    cog.quality === 'warning' ? 'text-nx-warning' : 'text-nx-error',
                  )}>
                    {cog.quality === 'good'
                      ? <CheckCircle2 size={11} className="mt-0.5 shrink-0" />
                      : <AlertTriangle size={11} className="mt-0.5 shrink-0" />
                    }
                    <span>{cog.message}</span>
                  </div>
                  <p className="text-[10px] text-nx-muted mt-1">
                    Position: {cog.x.toFixed(0)}% × {cog.y.toFixed(0)}%
                  </p>
                </div>
              )}
            </div>
          </div>

          {/* Legend bar */}
          <div className="flex items-center gap-4 px-3 h-7 border-t border-nx-border shrink-0 bg-nx-panel text-[10px] overflow-x-auto">
            <span className="text-nx-muted shrink-0">Legend:</span>
            <LegendDot color="#1D4ED8" label="Board/MCU" />
            <LegendDot color="#92400E" label="Battery" />
            <LegendDot color="#0F766E" label="Driver" />
            <LegendDot color="#15803D" label="Sensor" />
            <LegendDot color="#831843" label="Motor" />
            <LegendDot color="#6D28D9" label="Actuator" />
            <div className="flex-1 shrink-0" />
            <span className="text-nx-muted opacity-50 shrink-0">
              Physical layout from project file
            </span>
          </div>
        </>
      )}
    </div>
  )
}
