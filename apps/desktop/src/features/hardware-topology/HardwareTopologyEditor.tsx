import { useCallback, useState } from 'react'
import {
  RefreshCw, ZoomIn, ZoomOut, Maximize2,
  LayoutGrid, AlertCircle, AlertTriangle, CheckCircle2, Loader2,
} from 'lucide-react'
import { useHardwareTopology } from './useHardwareTopology'
import { TopologyCanvas } from './TopologyCanvas'
import { useProjectStore } from '@/stores/project-store'

export function HardwareTopologyEditor() {
  const activeProjectPath = useProjectStore((s) => s.activeProjectPath)
  const { nodes, edges, diagnosticCount, loading, error, reload } =
    useHardwareTopology(activeProjectPath)

  const [zoom, setZoom] = useState(1)
  const [pan, setPan] = useState({ x: 40, y: 40 })

  const fitAll = useCallback(() => {
    setZoom(1)
    setPan({ x: 40, y: 40 })
  }, [])

  const isEmpty = !loading && !error && nodes.length === 0

  return (
    <div className="flex-1 flex flex-col min-h-0 bg-nx-bg">
      {/* Toolbar */}
      <div className="flex items-center gap-1.5 px-3 h-10 border-b border-nx-border shrink-0 bg-nx-panel">
        <span className="text-xs font-semibold text-nx-text-2 mr-1">
          Hardware Topology
        </span>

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
          title="Run electrical validation"
        >
          <AlertCircle size={11} />
          Validate
        </button>

        <div className="w-px h-4 bg-nx-border mx-1" />

        <button
          onClick={() => void reload()}
          className="flex items-center gap-1 px-2 h-6 text-xs rounded hover:bg-nx-border text-nx-muted hover:text-nx-text-2 transition-colors"
          title="Re-run auto layout"
        >
          <LayoutGrid size={11} />
          Auto Layout
        </button>

        <div className="flex-1" />

        {/* Zoom controls */}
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

        {/* Status indicators */}
        {loading && (
          <span className="flex items-center gap-1 text-xs text-nx-muted">
            <Loader2 size={11} className="animate-spin" />
            Loading
          </span>
        )}
        {!loading && error == null && nodes.length > 0 && diagnosticCount === 0 && (
          <span className="flex items-center gap-1 text-xs text-nx-success">
            <CheckCircle2 size={11} />
            No issues
          </span>
        )}
        {!loading && error == null && diagnosticCount > 0 && (
          <span className="flex items-center gap-1 text-xs text-nx-warning">
            <AlertTriangle size={11} />
            {diagnosticCount} issue{diagnosticCount !== 1 ? 's' : ''}
          </span>
        )}

        <span className="text-[10px] text-nx-muted ml-1">
          {nodes.length} component{nodes.length !== 1 ? 's' : ''}
        </span>
      </div>

      {/* Canvas / states */}
      {loading && (
        <div className="flex-1 flex items-center justify-center text-nx-muted">
          <Loader2 size={20} className="animate-spin mr-2" />
          <span className="text-sm">Loading topology…</span>
        </div>
      )}

      {!loading && error != null && (
        <div className="flex-1 flex items-center justify-center">
          <div className="text-center">
            <AlertCircle size={24} className="text-nx-error mx-auto mb-2" />
            <p className="text-sm text-nx-text-2">{error}</p>
            <button
              onClick={() => void reload()}
              className="mt-2 text-xs text-nx-blue hover:underline"
            >
              Retry
            </button>
          </div>
        </div>
      )}

      {isEmpty && (
        <TopologyEmptyState />
      )}

      {!loading && error == null && nodes.length > 0 && (
        <TopologyCanvas
          nodes={nodes}
          edges={edges}
          zoom={zoom}
          pan={pan}
          onZoomChange={setZoom}
          onPanChange={setPan}
        />
      )}

      {/* Legend bar */}
      {!loading && error == null && nodes.length > 0 && (
        <div className="flex items-center gap-4 px-3 h-7 border-t border-nx-border shrink-0 bg-nx-panel text-[10px]">
          <span className="text-nx-muted">Net:</span>
          <span className="flex items-center gap-1 text-nx-muted">
            <span
              className="inline-block w-5 h-0.5 rounded"
              style={{ background: '#B45309' }}
            />
            Power
          </span>
          <span className="flex items-center gap-1 text-nx-muted">
            <span
              className="inline-block w-5 rounded"
              style={{
                height: 1,
                background: '#0369A1',
                borderTop: '1px dashed #0369A1',
              }}
            />
            Signal
          </span>
          <span className="flex items-center gap-1 text-nx-warning">
            <span
              className="inline-block w-5 h-0.5 rounded"
              style={{ background: '#D97706' }}
            />
            Warning
          </span>
          <div className="flex-1" />
          <span className="text-nx-muted opacity-60">
            Scroll to zoom · Drag background to pan
          </span>
        </div>
      )}
    </div>
  )
}

function TopologyEmptyState() {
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
        <svg
          width="64"
          height="64"
          viewBox="0 0 64 64"
          className="opacity-30"
          fill="none"
        >
          <rect
            x="4"
            y="20"
            width="24"
            height="24"
            rx="4"
            stroke="#9CA3AF"
            strokeWidth="1.5"
          />
          <rect
            x="36"
            y="20"
            width="24"
            height="24"
            rx="4"
            stroke="#9CA3AF"
            strokeWidth="1.5"
          />
          <line
            x1="28"
            y1="32"
            x2="36"
            y2="32"
            stroke="#9CA3AF"
            strokeWidth="1.5"
          />
        </svg>
        <p className="text-sm font-medium text-nx-text-2">No hardware components</p>
        <p className="text-xs text-nx-muted max-w-xs text-center leading-relaxed">
          Add components via the Component Library panel to see the hardware
          topology graph.
        </p>
        <p className="text-[10px] text-nx-muted opacity-50">
          TODO: Mutations route through C++ daemon
        </p>
      </div>
    </div>
  )
}
