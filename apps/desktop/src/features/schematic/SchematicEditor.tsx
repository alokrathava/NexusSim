import { useCallback, useState } from 'react'
import {
  RefreshCw, ZoomIn, ZoomOut, Maximize2,
  Tag, FileText, AlertCircle, AlertTriangle, CheckCircle2, Loader2,
  Download,
} from 'lucide-react'
import { useSchematic } from './useSchematic'
import { SchematicCanvas } from './SchematicCanvas'
import { useProjectStore } from '@/stores/project-store'

export function SchematicEditor() {
  const activeProjectPath = useProjectStore((s) => s.activeProjectPath)
  const {
    symbols, connections, diagnosticCount,
    loading, error,
    showNetLabels, setShowNetLabels,
    reload,
  } = useSchematic(activeProjectPath)

  const [zoom, setZoom] = useState(1)
  const [pan, setPan] = useState({ x: 60, y: 60 })

  const fitAll = useCallback(() => {
    setZoom(1)
    setPan({ x: 60, y: 60 })
  }, [])

  const isEmpty = !loading && error == null && symbols.length === 0

  function notImplemented(_label: string) {
    // Export pending daemon implementation — no-op until daemon export commands are ready.
  }

  return (
    <div className="flex-1 flex flex-col min-h-0 bg-nx-bg">
      {/* Toolbar */}
      <div className="flex items-center gap-1.5 px-3 h-10 border-b border-nx-border shrink-0 bg-nx-panel flex-wrap">
        <span className="text-xs font-semibold text-nx-text-2 mr-1">Schematic Diagram</span>

        <div className="w-px h-4 bg-nx-border mx-1" />

        <button
          onClick={() => void reload()}
          title="Reload"
          className="p-1.5 rounded hover:bg-nx-border text-nx-muted hover:text-nx-text-2 transition-colors"
        >
          <RefreshCw size={12} />
        </button>

        <button
          onClick={() => void reload()}
          className="flex items-center gap-1 px-2 h-6 text-xs rounded border border-nx-border hover:bg-nx-border text-nx-muted hover:text-nx-text-2 transition-colors"
          title="Re-run auto arrangement"
        >
          <FileText size={11} />
          Auto Arrange
        </button>

        <button
          onClick={() => setShowNetLabels(!showNetLabels)}
          className={[
            'flex items-center gap-1 px-2 h-6 text-xs rounded border transition-colors',
            showNetLabels
              ? 'bg-nx-blue bg-opacity-20 border-nx-blue text-nx-blue'
              : 'border-nx-border hover:bg-nx-border text-nx-muted hover:text-nx-text-2',
          ].join(' ')}
          title="Toggle net labels"
        >
          <Tag size={11} />
          Net Labels
        </button>

        <div className="w-px h-4 bg-nx-border mx-1" />

        {/* Export group */}
        <div className="flex items-center gap-0.5">
          {(['PDF', 'SVG', 'PNG', 'BOM'] as const).map((fmt) => (
            <button
              key={fmt}
              onClick={() => notImplemented(fmt)}
              className="flex items-center gap-0.5 px-1.5 h-6 text-[10px] rounded hover:bg-nx-border text-nx-muted hover:text-nx-text-2 transition-colors"
              title={`Export as ${fmt} — pending implementation`}
            >
              <Download size={9} />
              {fmt}
            </button>
          ))}
        </div>

        <div className="flex-1" />

        {/* Zoom */}
        <div className="flex items-center gap-0.5 mr-1">
          <button
            onClick={() => setZoom((z) => Math.max(0.2, z - 0.1))}
            className="p-1 rounded hover:bg-nx-border text-nx-muted hover:text-nx-text-2 transition-colors"
            title="Zoom out"
          >
            <ZoomOut size={12} />
          </button>
          <span className="text-[10px] text-nx-muted w-9 text-center tabular-nums">
            {Math.round(zoom * 100)}%
          </span>
          <button
            onClick={() => setZoom((z) => Math.min(2.5, z + 0.1))}
            className="p-1 rounded hover:bg-nx-border text-nx-muted hover:text-nx-text-2 transition-colors"
            title="Zoom in"
          >
            <ZoomIn size={12} />
          </button>
          <button
            onClick={fitAll}
            className="p-1 rounded hover:bg-nx-border text-nx-muted hover:text-nx-text-2 transition-colors"
            title="Fit all"
          >
            <Maximize2 size={12} />
          </button>
        </div>

        <div className="w-px h-4 bg-nx-border mx-1" />

        {/* Status */}
        {loading && (
          <span className="flex items-center gap-1 text-xs text-nx-muted">
            <Loader2 size={11} className="animate-spin" /> Loading
          </span>
        )}
        {!loading && error == null && symbols.length > 0 && diagnosticCount === 0 && (
          <span className="flex items-center gap-1 text-xs text-nx-success">
            <CheckCircle2 size={11} /> No issues
          </span>
        )}
        {!loading && error == null && diagnosticCount > 0 && (
          <span className="flex items-center gap-1 text-xs text-nx-warning">
            <AlertTriangle size={11} />
            {diagnosticCount} issue{diagnosticCount !== 1 ? 's' : ''}
          </span>
        )}
        <span className="text-[10px] text-nx-muted ml-1">
          {symbols.length} symbol{symbols.length !== 1 ? 's' : ''} · {connections.length} net{connections.length !== 1 ? 's' : ''}
        </span>
      </div>

      {/* Loading */}
      {loading && (
        <div className="flex-1 flex items-center justify-center text-nx-muted">
          <Loader2 size={20} className="animate-spin mr-2" />
          <span className="text-sm">Generating schematic…</span>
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

      {/* Empty */}
      {isEmpty && <SchematicEmptyState />}

      {/* Canvas */}
      {!loading && error == null && symbols.length > 0 && (
        <SchematicCanvas
          symbols={symbols}
          connections={connections}
          zoom={zoom}
          pan={pan}
          showNetLabels={showNetLabels}
          onZoomChange={setZoom}
          onPanChange={setPan}
        />
      )}

      {/* Legend */}
      {!loading && error == null && symbols.length > 0 && (
        <div className="flex items-center gap-5 px-3 h-7 border-t border-nx-border shrink-0 bg-nx-panel text-[10px]">
          <span className="text-nx-muted">Legend:</span>
          <span className="flex items-center gap-1 text-nx-muted">
            <span className="inline-block w-4 h-px bg-amber-600" />VCC rail
          </span>
          <span className="flex items-center gap-1 text-nx-muted">
            <span className="inline-block w-4 h-px" style={{ borderTop: '1px solid #0369A1' }} />Signal net
          </span>
          <span className="flex items-center gap-1 text-nx-muted">
            <span className="inline-block w-4 h-px" style={{ borderTop: '1px dashed #D97706' }} />Warning
          </span>
          <div className="flex-1" />
          <span className="text-nx-muted opacity-50">Scroll to zoom · Drag to pan</span>
        </div>
      )}
    </div>
  )
}

function SchematicEmptyState() {
  return (
    <div className="flex-1 flex flex-col items-center justify-center text-nx-muted select-none relative">
      <div
        className="absolute inset-0 pointer-events-none opacity-[0.03]"
        style={{
          backgroundImage: 'radial-gradient(circle, #38BDF8 1px, transparent 1px)',
          backgroundSize: '24px 24px',
        }}
      />
      <div className="relative flex flex-col items-center gap-3">
        <svg width="64" height="64" viewBox="0 0 64 64" fill="none" className="opacity-30">
          <rect x="8" y="16" width="20" height="32" rx="2" stroke="#9CA3AF" strokeWidth="1.5" />
          <rect x="36" y="16" width="20" height="32" rx="2" stroke="#9CA3AF" strokeWidth="1.5" />
          <line x1="28" y1="28" x2="36" y2="28" stroke="#9CA3AF" strokeWidth="1.5" />
          <line x1="28" y1="36" x2="36" y2="36" stroke="#9CA3AF" strokeWidth="1.5" />
          <line x1="4"  y1="28" x2="8"  y2="28" stroke="#9CA3AF" strokeWidth="1.5" />
          <line x1="56" y1="36" x2="60" y2="36" stroke="#9CA3AF" strokeWidth="1.5" />
        </svg>
        <p className="text-sm font-medium text-nx-text-2">No schematic data</p>
        <p className="text-xs text-nx-muted max-w-xs text-center leading-relaxed">
          Add components and wire them in the Hardware Topology view to generate the schematic.
        </p>
      </div>
    </div>
  )
}
