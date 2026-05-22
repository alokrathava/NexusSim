import {
  Cpu, Battery, Wifi, Monitor, Cog, Zap,
  Layers, Radio, GripVertical, Search, SlidersHorizontal,
  ChevronRight,
} from 'lucide-react'
import { clsx } from 'clsx'
import { useComponentLibrary, COMPONENT_CATEGORIES, type ComponentCategory } from './useComponentLibrary'
import { ComponentDetailPane } from './ComponentDetail'
import type { ComponentSummary } from '@/services/daemon/daemonTypes'

// ── Category icons ────────────────────────────────────────────────────────────

function CategoryIcon({ category, size = 12 }: { category: string; size?: number }) {
  const top = category.split('/')[0]
  const props = { size, className: 'shrink-0' }
  switch (top) {
    case 'Boards':     return <Cpu {...props} className={clsx(props.className, 'text-nx-blue')} />
    case 'Sensors':    return <Radio {...props} className={clsx(props.className, 'text-nx-info')} />
    case 'Actuators':  return <Zap {...props} className={clsx(props.className, 'text-nx-warning')} />
    case 'Power':      return <Battery {...props} className={clsx(props.className, 'text-nx-success')} />
    case 'Drivers':    return <Layers {...props} className={clsx(props.className, 'text-nx-text-2')} />
    case 'Network':    return <Wifi {...props} className={clsx(props.className, 'text-nx-blue')} />
    case 'Displays':   return <Monitor {...props} className={clsx(props.className, 'text-nx-info')} />
    case 'Mechanical': return <Cog {...props} className={clsx(props.className, 'text-nx-text-2')} />
    default:           return <Cpu {...props} className={clsx(props.className, 'text-nx-muted')} />
  }
}

// ── Category filter pills ─────────────────────────────────────────────────────

interface CategoryPillsProps {
  active: ComponentCategory
  onChange: (cat: ComponentCategory) => void
}

function CategoryPills({ active, onChange }: CategoryPillsProps) {
  return (
    <div className="flex gap-1 overflow-x-auto px-2 py-1.5 no-scrollbar">
      {COMPONENT_CATEGORIES.map((cat) => (
        <button
          key={cat}
          onClick={() => onChange(cat)}
          className={clsx(
            'shrink-0 px-2 h-5 rounded text-2xs font-medium transition-colors',
            active === cat
              ? 'bg-nx-blue/20 text-nx-blue'
              : 'bg-nx-muted/10 text-nx-muted hover:text-nx-text-2 hover:bg-nx-muted/20',
          )}
        >
          {cat}
        </button>
      ))}
    </div>
  )
}

// ── Component row ─────────────────────────────────────────────────────────────

interface ComponentRowProps {
  component: ComponentSummary
  selected: boolean
  onClick: () => void
}

function ComponentRow({ component, selected, onClick }: ComponentRowProps) {
  const subCategory = component.category.split('/').slice(1).join(' / ')

  return (
    <div
      onClick={onClick}
      className={clsx(
        'flex items-center gap-2 px-2 h-[38px] cursor-pointer select-none transition-colors group',
        selected
          ? 'bg-nx-blue/10 text-nx-text'
          : 'text-nx-text-2 hover:bg-nx-panel-hov hover:text-nx-text',
      )}
    >
      {/* Drag handle */}
      <GripVertical
        size={11}
        className="shrink-0 text-nx-muted opacity-0 group-hover:opacity-100 transition-opacity cursor-grab"
      />

      {/* Icon */}
      <CategoryIcon category={component.category} size={13} />

      {/* Text */}
      <div className="flex-1 min-w-0">
        <p className="text-xs leading-tight truncate">{component.name}</p>
        {subCategory && (
          <p className="text-2xs text-nx-muted truncate leading-tight">{subCategory}</p>
        )}
      </div>

      {/* Expand indicator when selected */}
      {selected && (
        <ChevronRight size={11} className="shrink-0 text-nx-blue" />
      )}
    </div>
  )
}

// ── Group header ──────────────────────────────────────────────────────────────

function GroupHeader({ label, count }: { label: string; count: number }) {
  return (
    <div className="flex items-center justify-between px-3 pt-2 pb-0.5">
      <span className="text-2xs font-semibold uppercase tracking-widest text-nx-muted">{label}</span>
      <span className="text-2xs text-nx-muted">{count}</span>
    </div>
  )
}

// ── Panel header ──────────────────────────────────────────────────────────────

function PanelHeader({ title, actions }: { title: string; actions?: React.ReactNode }) {
  return (
    <div className="flex items-center justify-between px-3 h-8 shrink-0 border-b border-nx-border">
      <span className="text-2xs font-semibold uppercase tracking-widest text-nx-muted">
        {title}
      </span>
      {actions}
    </div>
  )
}

// ── ComponentLibraryPanel ─────────────────────────────────────────────────────

export function ComponentLibraryPanel() {
  const {
    loading,
    error,
    searchQuery, setSearchQuery,
    activeCategory, setActiveCategory,
    simOnly, setSimOnly,
    grouped,
    selectedId, selectedDetail, detailLoading,
    selectComponent,
  } = useComponentLibrary()

  return (
    <div className="flex flex-col h-full overflow-hidden">
      <PanelHeader
        title="Component Library"
        actions={
          <button
            title={simOnly ? 'Show all components' : 'Show simulated only'}
            onClick={() => setSimOnly((v) => !v)}
            className={clsx(
              'transition-colors',
              simOnly ? 'text-nx-blue' : 'text-nx-muted hover:text-nx-text-2',
            )}
          >
            <SlidersHorizontal size={13} />
          </button>
        }
      />

      {/* Search */}
      <div className="px-2 pt-1.5 pb-0 shrink-0">
        <div className="flex items-center gap-1.5 bg-nx-panel border border-nx-border rounded px-2 h-7 focus-within:border-nx-blue transition-colors">
          <Search size={11} className="shrink-0 text-nx-muted" />
          <input
            type="text"
            value={searchQuery}
            onChange={(e) => setSearchQuery(e.target.value)}
            placeholder="Search components…"
            className="flex-1 bg-transparent text-xs text-nx-text placeholder-nx-muted focus:outline-none"
          />
        </div>
      </div>

      {/* Category pills */}
      <CategoryPills active={activeCategory} onChange={setActiveCategory} />

      {/* Component list + detail split */}
      <div className="flex-1 flex flex-col min-h-0 overflow-hidden">
        {/* Scrollable list */}
        <div
          className={clsx(
            'overflow-y-auto',
            selectedDetail ? 'flex-none' : 'flex-1',
          )}
          style={selectedDetail ? { maxHeight: '55%' } : undefined}
        >
          {loading && (
            <p className="text-xs text-nx-muted text-center py-6">Loading…</p>
          )}
          {!loading && error && (
            <p className="text-xs text-nx-error text-center py-6 px-3">{error}</p>
          )}
          {!loading && !error && grouped.length === 0 && (
            <p className="text-xs text-nx-muted text-center py-6">No components found.</p>
          )}
          {!loading && !error && grouped.map(({ category, items }) => (
            <div key={category}>
              <GroupHeader label={category} count={items.length} />
              {items.map((c) => (
                <ComponentRow
                  key={c.id}
                  component={c}
                  selected={c.id === selectedId}
                  onClick={() => selectComponent(c.id)}
                />
              ))}
            </div>
          ))}
        </div>

        {/* Detail pane */}
        {(selectedDetail || detailLoading) && (
          <>
            <div className="h-px bg-nx-border shrink-0" />
            <div className="flex-1 min-h-0 overflow-hidden">
              <ComponentDetailPane
                component={selectedDetail ?? {
                  id: selectedId ?? '',
                  name: '',
                  category: '',
                  description: '',
                  simulationLevel: '',
                  validationStatus: '',
                  tags: [],
                  pins: [],
                  validationIssues: [],
                }}
                loading={detailLoading}
                onClose={() => selectComponent(selectedId ?? '')}
              />
            </div>
          </>
        )}
      </div>
    </div>
  )
}
