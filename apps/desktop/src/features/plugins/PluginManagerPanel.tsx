import { Puzzle, Search, CheckCircle2, XCircle, AlertCircle, HelpCircle, Package, Loader2 } from 'lucide-react'
import { clsx } from 'clsx'
import { usePlugins } from './usePlugins'
import type { Plugin, PluginStatus, CompatStatus, ContribType } from './usePlugins'

const STATUS_LABEL: Record<PluginStatus, string> = {
  enabled:      'Enabled',
  disabled:     'Disabled',
  incompatible: 'Incompatible',
  error:        'Error',
}

const STATUS_COLOR: Record<PluginStatus, string> = {
  enabled:      'text-nx-success',
  disabled:     'text-nx-muted',
  incompatible: 'text-nx-error',
  error:        'text-nx-error',
}

const COMPAT_ICON: Record<CompatStatus, React.ReactNode> = {
  compatible:   <CheckCircle2 size={11} className="text-nx-success" />,
  incompatible: <XCircle      size={11} className="text-nx-error" />,
  unknown:      <HelpCircle   size={11} className="text-nx-warning" />,
}

const CONTRIB_BADGE: Record<ContribType, string> = {
  component:  'bg-nx-blue/20 text-nx-blue',
  validator:  'bg-nx-warning/20 text-nx-warning',
  simulation: 'bg-nx-success/20 text-nx-success',
  ui:         'bg-purple-500/20 text-purple-300',
}

function PluginRow({
  plugin,
  selected,
  onSelect,
  onToggle,
}: {
  plugin: Plugin
  selected: boolean
  onSelect: () => void
  onToggle: () => void
}) {
  return (
    <div
      onClick={onSelect}
      className={clsx(
        'px-3 py-2 cursor-pointer border-b border-nx-border/50 transition-colors select-none',
        selected ? 'bg-nx-blue/10' : 'hover:bg-nx-panel-hov',
      )}
    >
      <div className="flex items-start gap-2">
        <Package size={12} className={clsx('mt-0.5 shrink-0', STATUS_COLOR[plugin.status])} />
        <div className="flex-1 min-w-0">
          <div className="flex items-center gap-1.5">
            <span className="text-xs font-medium text-nx-text-2 truncate">{plugin.name}</span>
            <span className="text-[10px] text-nx-muted shrink-0">v{plugin.version}</span>
          </div>
          <div className="flex items-center gap-1.5 mt-0.5">
            {COMPAT_ICON[plugin.compatibilityStatus]}
            <span className={clsx('text-[10px] font-medium', STATUS_COLOR[plugin.status])}>
              {STATUS_LABEL[plugin.status]}
            </span>
            <span className="text-[10px] text-nx-muted">· {plugin.author}</span>
          </div>
        </div>
        {plugin.compatibilityStatus !== 'incompatible' && (
          <button
            onClick={(e) => { e.stopPropagation(); onToggle() }}
            className={clsx(
              'shrink-0 px-2 h-5 rounded text-[10px] font-medium transition-colors',
              plugin.status === 'enabled'
                ? 'bg-nx-success/20 text-nx-success hover:bg-nx-success/30'
                : 'bg-nx-border text-nx-muted hover:bg-nx-panel-hov hover:text-nx-text-2',
            )}
          >
            {plugin.status === 'enabled' ? 'Disable' : 'Enable'}
          </button>
        )}
      </div>
    </div>
  )
}

function PluginDetail({ plugin }: { plugin: Plugin }) {
  return (
    <div className="border-t border-nx-border p-3 bg-nx-bg-2 shrink-0 space-y-2 text-[11px]">
      <p className="font-semibold text-nx-text">{plugin.name}</p>
      <p className="text-nx-muted leading-relaxed">{plugin.description}</p>

      <div className="flex gap-4">
        <span className="text-nx-muted">License: <span className="text-nx-text-2">{plugin.license}</span></span>
        <span className="text-nx-muted">Target: <span className="font-mono text-nx-text-2">{plugin.nexusSimVersion}</span></span>
      </div>

      {plugin.contributions.length > 0 && (
        <div>
          <p className="text-nx-muted mb-1">Contributes:</p>
          <div className="flex flex-wrap gap-1">
            {plugin.contributions.map((c) => (
              <span
                key={c.id}
                className={clsx('px-1.5 py-0.5 rounded text-[10px] font-medium', CONTRIB_BADGE[c.type])}
              >
                {c.type}: {c.name}
              </span>
            ))}
          </div>
        </div>
      )}

      {plugin.compatibilityStatus === 'incompatible' && (
        <div className="flex items-center gap-1.5 text-nx-error">
          <AlertCircle size={11} />
          <span>Incompatible with current NexusSim version. Cannot be enabled.</span>
        </div>
      )}
      {plugin.compatibilityStatus === 'unknown' && (
        <div className="flex items-center gap-1.5 text-nx-warning">
          <HelpCircle size={11} />
          <span>Compatibility unknown. Requires NexusSim {plugin.nexusSimVersion}.</span>
        </div>
      )}
    </div>
  )
}

export function PluginManagerPanel() {
  const { plugins, allPlugins, loading, error, noProject, selectedId, setSelectedId, selectedPlugin, search, setSearch, togglePlugin } =
    usePlugins()

  const enabledCount = allPlugins.filter((p) => p.status === 'enabled').length

  function renderList() {
    if (loading) {
      return (
        <div className="flex items-center justify-center gap-2 py-8 text-xs text-nx-muted">
          <Loader2 size={12} className="animate-spin" /> Loading…
        </div>
      )
    }
    if (error) {
      return (
        <div className="px-3 py-4 text-xs text-nx-error text-center">{error}</div>
      )
    }
    if (noProject) {
      return (
        <p className="px-3 py-4 text-xs text-nx-muted text-center">
          Open a project to view installed plugins.
        </p>
      )
    }
    if (plugins.length === 0) {
      return (
        <p className="px-3 py-4 text-xs text-nx-muted text-center">
          {search ? 'No plugins match.' : 'No plugins installed.'}
        </p>
      )
    }
    return plugins.map((p) => (
      <PluginRow
        key={p.id}
        plugin={p}
        selected={selectedId === p.id}
        onSelect={() => setSelectedId(p.id)}
        onToggle={() => togglePlugin(p.id)}
      />
    ))
  }

  return (
    <div className="flex flex-col h-full overflow-hidden">
      {/* Header */}
      <div className="flex items-center gap-2 px-3 h-9 border-b border-nx-border shrink-0">
        <Puzzle size={13} className="text-nx-blue" />
        <span className="text-xs font-semibold text-nx-text-2 uppercase tracking-wider flex-1">
          Plugins
        </span>
        {!noProject && (
          <span className="text-[10px] text-nx-muted">{enabledCount}/{allPlugins.length}</span>
        )}
      </div>

      {/* Search */}
      <div className="px-2 py-1.5 border-b border-nx-border shrink-0">
        <div className="flex items-center gap-1.5 bg-nx-bg-2 border border-nx-border rounded px-2 h-7">
          <Search size={11} className="text-nx-muted shrink-0" />
          <input
            type="text"
            value={search}
            onChange={(e) => setSearch(e.target.value)}
            placeholder="Search plugins…"
            className="flex-1 bg-transparent text-xs text-nx-text placeholder:text-nx-muted outline-none min-w-0"
          />
        </div>
      </div>

      {/* Plugin list */}
      <div className="flex-1 overflow-y-auto">{renderList()}</div>

      {/* Selected plugin detail */}
      {selectedPlugin && <PluginDetail plugin={selectedPlugin} />}
    </div>
  )
}
