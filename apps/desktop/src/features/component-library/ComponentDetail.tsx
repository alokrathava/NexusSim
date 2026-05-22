import { Tag, Zap, CheckCircle2, AlertTriangle, X, Plus } from 'lucide-react'
import { clsx } from 'clsx'
import type { ComponentDetail, ComponentPin } from '@/services/daemon/daemonTypes'

// ── Helpers ───────────────────────────────────────────────────────────────────

function simLevelColor(level: string) {
  switch (level) {
    case 'functional': return 'text-nx-success bg-nx-success/10'
    case 'placeholder': return 'text-nx-warning bg-nx-warning/10'
    default: return 'text-nx-muted bg-nx-muted/10'
  }
}

function validationColor(status: string) {
  switch (status) {
    case 'official': return 'text-nx-blue bg-nx-blue/10'
    case 'community': return 'text-nx-text-2 bg-nx-muted/10'
    default: return 'text-nx-muted bg-nx-muted/10'
  }
}

function PinTypeChip({ type }: { type: string }) {
  const colors: Record<string, string> = {
    power:   'text-nx-warning bg-nx-warning/10',
    ground:  'text-nx-muted  bg-nx-muted/10',
    digital: 'text-nx-info   bg-nx-info/10',
    pwm:     'text-nx-success bg-nx-success/10',
    i2c:     'text-nx-blue   bg-nx-blue/10',
    spi:     'text-nx-blue   bg-nx-blue/10',
  }
  return (
    <span className={clsx('px-1 rounded text-2xs font-mono', colors[type] ?? 'text-nx-muted bg-nx-muted/10')}>
      {type}
    </span>
  )
}

// ── Pin table ─────────────────────────────────────────────────────────────────

function PinTable({ pins }: { pins: ComponentPin[] }) {
  if (pins.length === 0) return <p className="text-2xs text-nx-muted italic">No pin data.</p>
  return (
    <table className="w-full text-2xs">
      <thead>
        <tr className="text-nx-muted">
          <th className="text-left font-medium pb-0.5">Pin</th>
          <th className="text-left font-medium pb-0.5">Type</th>
          <th className="text-right font-medium pb-0.5">V</th>
        </tr>
      </thead>
      <tbody>
        {pins.map((pin) => (
          <tr key={pin.id} className="border-t border-nx-border/40">
            <td className="py-px font-mono text-nx-text pr-2">{pin.id}</td>
            <td className="py-px"><PinTypeChip type={pin.type} /></td>
            <td className="py-px text-right text-nx-muted">{pin.voltage}V</td>
          </tr>
        ))}
      </tbody>
    </table>
  )
}

// ── ComponentDetail ───────────────────────────────────────────────────────────

interface ComponentDetailProps {
  component: ComponentDetail
  loading: boolean
  onClose: () => void
}

export function ComponentDetailPane({ component, loading, onClose }: ComponentDetailProps) {
  if (loading) {
    return (
      <div className="flex items-center justify-center h-full text-nx-muted text-xs">
        Loading…
      </div>
    )
  }

  const categoryParts = component.category.split('/')
  const topCategory = categoryParts[0]
  const subCategory = categoryParts.slice(1).join(' / ')

  return (
    <div className="flex flex-col h-full overflow-hidden">
      {/* Header */}
      <div className="flex items-start justify-between px-3 pt-2 pb-1 shrink-0 border-b border-nx-border">
        <div className="flex-1 min-w-0 pr-2">
          <p className="text-xs font-semibold text-nx-text leading-tight truncate">{component.name}</p>
          <p className="text-2xs text-nx-muted mt-0.5 truncate">
            {topCategory}{subCategory ? ` / ${subCategory}` : ''}
          </p>
        </div>
        <button
          className="text-nx-muted hover:text-nx-text-2 transition-colors shrink-0"
          onClick={onClose}
        >
          <X size={12} />
        </button>
      </div>

      {/* Scrollable body */}
      <div className="flex-1 overflow-y-auto px-3 py-2 space-y-2.5">
        {/* Badges */}
        <div className="flex flex-wrap gap-1">
          <span className={clsx('px-1.5 py-0.5 rounded text-2xs font-medium', simLevelColor(component.simulationLevel))}>
            <Zap size={9} className="inline mr-0.5" />
            {component.simulationLevel}
          </span>
          <span className={clsx('px-1.5 py-0.5 rounded text-2xs font-medium', validationColor(component.validationStatus))}>
            <CheckCircle2 size={9} className="inline mr-0.5" />
            {component.validationStatus}
          </span>
        </div>

        {/* Description */}
        <p className="text-2xs text-nx-text-2 leading-relaxed">{component.description}</p>

        {/* Tags */}
        {component.tags.length > 0 && (
          <div className="flex flex-wrap gap-1">
            {component.tags.map((tag) => (
              <span key={tag} className="flex items-center gap-0.5 px-1.5 py-0.5 rounded text-2xs text-nx-muted bg-nx-muted/10">
                <Tag size={8} />
                {tag}
              </span>
            ))}
          </div>
        )}

        {/* Validation issues */}
        {component.validationIssues.length > 0 && (
          <div className="space-y-1">
            {component.validationIssues.map((issue, i) => (
              <div key={i} className="flex items-start gap-1.5 text-2xs text-nx-warning">
                <AlertTriangle size={10} className="mt-0.5 shrink-0" />
                {issue}
              </div>
            ))}
          </div>
        )}

        {/* Pins */}
        <div>
          <p className="text-2xs font-semibold text-nx-muted uppercase tracking-wide mb-1">Pins</p>
          <PinTable pins={component.pins} />
        </div>

        {/* ID */}
        <p className="text-2xs text-nx-muted font-mono break-all">{component.id}</p>
      </div>

      {/* Footer actions */}
      <div className="px-3 py-2 border-t border-nx-border shrink-0">
        <button
          disabled
          title="Add to Project — pending hardware canvas integration"
          className="w-full flex items-center justify-center gap-1.5 h-7 rounded text-xs font-medium bg-nx-border text-nx-muted cursor-not-allowed"
        >
          <Plus size={12} />
          Add to Project
        </button>
        <p className="text-2xs text-nx-muted text-center mt-1">
          Pending hardware canvas integration
        </p>
      </div>
    </div>
  )
}
