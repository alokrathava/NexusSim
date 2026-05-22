import { useState } from 'react'
import {
  RefreshCw, Plus, Trash2,
  AlertTriangle, CheckCircle2, Loader2, AlertCircle,
  Info,
} from 'lucide-react'
import { clsx } from 'clsx'
import { useWiringDiagram } from './useWiringDiagram'
import type { NetType, WireRow } from './types'
import { useProjectStore } from '@/stores/project-store'

// ── Net type badge ────────────────────────────────────────────────────────────

const NET_TYPE_META: Record<NetType, { label: string; color: string }> = {
  power:  { label: 'PWR', color: '#B45309' },
  ground: { label: 'GND', color: '#6B7280' },
  signal: { label: 'SIG', color: '#0369A1' },
}

function NetBadge({ type }: { type: NetType }) {
  const { label, color } = NET_TYPE_META[type]
  return (
    <span
      className="inline-block px-1.5 py-0 text-[9px] font-mono rounded font-semibold"
      style={{ background: `${color}22`, color }}
    >
      {label}
    </span>
  )
}

// ── Status cell ───────────────────────────────────────────────────────────────

function StatusCell({ row }: { row: WireRow }) {
  if (row.status === 'error') {
    return (
      <span title={row.warningMessage}>
        <AlertCircle size={13} className="text-nx-error" />
      </span>
    )
  }
  if (row.status === 'warning') {
    return (
      <span title={row.warningMessage} className="cursor-help">
        <AlertTriangle size={13} className="text-nx-warning" />
      </span>
    )
  }
  return <CheckCircle2 size={13} className="text-nx-success" />
}

// ── Main editor ───────────────────────────────────────────────────────────────

export function WiringDiagramEditor() {
  const activeProjectPath = useProjectStore((s) => s.activeProjectPath)
  const { rows, diagnosticCount, loading, error, reload } =
    useWiringDiagram(activeProjectPath)

  const [selectedId, setSelectedId] = useState<string | null>(null)
  const [notification, setNotification] = useState<string | null>(null)

  function showNotification(msg: string) {
    setNotification(msg)
    setTimeout(() => setNotification(null), 4000)
  }

  // Group rows by net
  interface NetGroup {
    netId: string
    netName: string
    netType: NetType
    rows: WireRow[]
  }
  const netGroups: NetGroup[] = []
  const seen = new Set<string>()
  for (const row of rows) {
    if (!seen.has(row.netId)) {
      seen.add(row.netId)
      netGroups.push({ netId: row.netId, netName: row.netName, netType: row.netType, rows: [] })
    }
    netGroups[netGroups.length - 1].rows.push(row)
  }

  const selectedRow = rows.find((r) => r.id === selectedId)

  return (
    <div className="flex-1 flex flex-col min-h-0 bg-nx-bg">
      {/* Toolbar */}
      <div className="flex items-center gap-1.5 px-3 h-10 border-b border-nx-border shrink-0 bg-nx-panel">
        <span className="text-xs font-semibold text-nx-text-2 mr-1">Wiring Diagram</span>

        <div className="w-px h-4 bg-nx-border mx-1" />

        <button
          onClick={() => void reload()}
          title="Reload"
          className="p-1.5 rounded hover:bg-nx-border text-nx-muted hover:text-nx-text-2 transition-colors"
        >
          <RefreshCw size={12} />
        </button>

        <button
          onClick={() =>
            showNotification(
              'Pin picker not yet available. Connection mutations route through the C++ daemon in a future task.',
            )
          }
          className="flex items-center gap-1 px-2 h-6 text-xs rounded bg-nx-blue text-white hover:opacity-90 transition-opacity"
          title="Add wire connection"
        >
          <Plus size={11} />
          Add Connection
        </button>

        {selectedId && (
          <button
            onClick={() => {
              showNotification(
                'Remove connection: daemon mutation not yet available. Deselecting.',
              )
              setSelectedId(null)
            }}
            className="flex items-center gap-1 px-2 h-6 text-xs rounded bg-nx-error text-white hover:opacity-90 transition-opacity"
            title="Remove selected connection"
          >
            <Trash2 size={11} />
            Remove
          </button>
        )}

        <div className="flex-1" />

        {loading && (
          <span className="flex items-center gap-1 text-xs text-nx-muted">
            <Loader2 size={11} className="animate-spin" />
            Loading
          </span>
        )}
        {!loading && error == null && rows.length > 0 && diagnosticCount === 0 && (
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
          {rows.length} connection{rows.length !== 1 ? 's' : ''}
        </span>
      </div>

      {/* Inline notification */}
      {notification && (
        <div className="flex items-start gap-2 mx-3 mt-2 px-3 py-2 rounded border border-nx-info bg-nx-bg-2 text-[11px] text-nx-info">
          <Info size={12} className="shrink-0 mt-0.5" />
          <span>{notification}</span>
        </div>
      )}

      {/* Loading state */}
      {loading && (
        <div className="flex-1 flex items-center justify-center text-nx-muted">
          <Loader2 size={20} className="animate-spin mr-2" />
          <span className="text-sm">Loading wiring data…</span>
        </div>
      )}

      {/* Error state */}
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

      {/* Empty state */}
      {!loading && error == null && rows.length === 0 && (
        <WiringEmptyState
          onAdd={() =>
            showNotification(
              'Pin picker not yet available. Mutations route through the C++ daemon.',
            )
          }
        />
      )}

      {/* Main table */}
      {!loading && error == null && rows.length > 0 && (
        <div className="flex-1 overflow-auto">
          <table className="w-full text-xs border-collapse">
            <thead>
              <tr className="sticky top-0 bg-nx-panel z-10 border-b border-nx-border">
                <th className="px-3 py-2 text-left text-nx-muted font-medium w-28">Net</th>
                <th className="px-2 py-2 text-left text-nx-muted font-medium w-12">Type</th>
                <th className="px-3 py-2 text-left text-nx-muted font-medium">From · Pin</th>
                <th className="px-2 py-2 text-center text-nx-muted font-medium w-6">→</th>
                <th className="px-3 py-2 text-left text-nx-muted font-medium">To · Pin</th>
                <th className="px-3 py-2 text-center text-nx-muted font-medium w-14">Status</th>
              </tr>
            </thead>
            <tbody>
              {netGroups.map((group) => (
                <NetGroupRows
                  key={group.netId}
                  group={group}
                  selectedId={selectedId}
                  onSelect={(id) => setSelectedId((prev) => (prev === id ? null : id))}
                />
              ))}
            </tbody>
          </table>

          {/* Selected row warning detail */}
          {selectedRow?.warningMessage && (
            <div className="mx-3 my-3 p-3 rounded border border-nx-warning bg-nx-bg-2 text-[11px]">
              <p className="text-nx-warning font-semibold mb-1 flex items-center gap-1">
                <AlertTriangle size={11} />
                Validation warning
              </p>
              <p className="text-nx-text-2">{selectedRow.warningMessage}</p>
              <p className="text-nx-muted mt-1">
                See the Problems panel for the full suggested fix.
              </p>
            </div>
          )}

          {/* Diagnostic summary */}
          {diagnosticCount > 0 && !selectedRow?.warningMessage && (
            <div className="mx-3 my-3 p-3 rounded border border-nx-border bg-nx-bg-2 text-[11px]">
              <p className="text-nx-warning font-semibold mb-1 flex items-center gap-1">
                <AlertTriangle size={11} />
                {diagnosticCount} validation issue{diagnosticCount !== 1 ? 's' : ''} found
              </p>
              <p className="text-nx-muted">
                Hover the ▲ icon or click a highlighted row for details. Open
                the Problems panel for the full diagnostic list.
              </p>
            </div>
          )}
        </div>
      )}

      {/* Status bar */}
      {!loading && error == null && (
        <div className="flex items-center gap-4 px-3 h-7 border-t border-nx-border shrink-0 bg-nx-panel text-[10px]">
          <span className="text-nx-muted">
            {netGroups.length} net{netGroups.length !== 1 ? 's' : ''} ·{' '}
            {rows.length} connection{rows.length !== 1 ? 's' : ''}
          </span>
          {selectedId && (
            <span className="text-nx-blue">Row selected — click Remove to delete</span>
          )}
          <div className="flex-1" />
          <span className="text-nx-muted opacity-50">
            TODO: Pin picker · mutations route through daemon
          </span>
        </div>
      )}
    </div>
  )
}

// ── Net group rows ─────────────────────────────────────────────────────────────

interface NetGroupRowsProps {
  group: { netId: string; netName: string; netType: NetType; rows: WireRow[] }
  selectedId: string | null
  onSelect: (id: string) => void
}

function NetGroupRows({ group, selectedId, onSelect }: NetGroupRowsProps) {
  return (
    <>
      {/* Group header */}
      <tr className="bg-nx-bg-2">
        <td
          colSpan={6}
          className="px-3 py-1 border-b border-t border-nx-border"
        >
          <span className="text-[10px] font-semibold text-nx-muted uppercase tracking-wider mr-2">
            {group.netName}
          </span>
          <NetBadge type={group.netType} />
        </td>
      </tr>

      {/* Connection rows */}
      {group.rows.map((row) => {
        const isSelected = selectedId === row.id
        return (
          <tr
            key={row.id}
            onClick={() => onSelect(row.id)}
            className={clsx(
              'border-b border-nx-border cursor-pointer transition-colors',
              isSelected
                ? 'bg-nx-blue bg-opacity-[0.08]'
                : row.status === 'error'
                ? 'bg-nx-error bg-opacity-[0.05] hover:bg-opacity-[0.08]'
                : row.status === 'warning'
                ? 'bg-nx-warning bg-opacity-[0.04] hover:bg-opacity-[0.07]'
                : 'hover:bg-nx-panel-hov',
            )}
          >
            <td className="px-3 py-2">
              <span className="font-mono text-[11px] text-nx-text-2">{row.netName}</span>
            </td>
            <td className="px-2 py-2">
              <NetBadge type={row.netType} />
            </td>
            <td className="px-3 py-2 text-[11px]">
              <span className="text-nx-text-2">{row.fromDisplayName}</span>
              <span className="text-nx-muted">.</span>
              <span className="font-mono text-nx-blue">{row.fromPin}</span>
            </td>
            <td className="px-2 py-2 text-center text-nx-muted">→</td>
            <td className="px-3 py-2 text-[11px]">
              <span className="text-nx-text-2">{row.toDisplayName}</span>
              <span className="text-nx-muted">.</span>
              <span className="font-mono text-nx-blue">{row.toPin}</span>
            </td>
            <td className="px-3 py-2 text-center">
              <StatusCell row={row} />
            </td>
          </tr>
        )
      })}
    </>
  )
}

// ── Empty state ───────────────────────────────────────────────────────────────

function WiringEmptyState({ onAdd }: { onAdd: () => void }) {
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
          height="48"
          viewBox="0 0 64 48"
          fill="none"
          className="opacity-30"
        >
          <circle cx="10" cy="24" r="5" stroke="#9CA3AF" strokeWidth="1.5" />
          <circle cx="54" cy="24" r="5" stroke="#9CA3AF" strokeWidth="1.5" />
          <line
            x1="15"
            y1="24"
            x2="49"
            y2="24"
            stroke="#9CA3AF"
            strokeWidth="1.5"
            strokeDasharray="4 3"
          />
        </svg>
        <p className="text-sm font-medium text-nx-text-2">No wiring connections</p>
        <p className="text-xs text-nx-muted max-w-xs text-center leading-relaxed">
          Add components and connect their pins to populate the connection table.
        </p>
        <button
          onClick={onAdd}
          className="flex items-center gap-1 px-3 h-7 text-xs rounded bg-nx-blue text-white hover:opacity-90 transition-opacity"
        >
          <Plus size={11} />
          Add First Connection
        </button>
      </div>
    </div>
  )
}
