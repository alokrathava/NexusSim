import {
  Bot, Loader2, CheckCircle2, XCircle, ShieldCheck, ShieldOff,
  Play, FileJson, ChevronDown, ChevronRight, FolderOpen,
} from 'lucide-react'
import { useState } from 'react'
import { clsx } from 'clsx'
import { useMcp } from './useMcp'
import type { McpTool, McpResource, McpSafetyLevel, McpCategory } from './useMcp'

const CATEGORY_COLOR: Record<McpCategory, string> = {
  project:     'text-nx-blue',
  simulation:  'text-nx-success',
  diagnostics: 'text-nx-warning',
  registry:    'text-purple-300',
  ai:          'text-nx-muted',
}

const SAFETY_ICON: Record<McpSafetyLevel, React.ReactNode> = {
  'read-only': <ShieldCheck size={10} className="text-nx-success" />,
  'mutating':  <ShieldOff  size={10} className="text-nx-warning" />,
  'restricted':<ShieldOff  size={10} className="text-nx-error" />,
}

function ToolRow({
  tool,
  onCall,
  calling,
}: {
  tool: McpTool
  onCall: () => void
  calling: boolean
}) {
  const [open, setOpen] = useState(false)

  return (
    <div className="border-b border-nx-border/50">
      <div
        className="flex items-center gap-2 px-3 py-1.5 cursor-pointer hover:bg-nx-panel-hov transition-colors"
        onClick={() => setOpen((v) => !v)}
      >
        {open ? <ChevronDown size={10} className="text-nx-muted shrink-0" /> : <ChevronRight size={10} className="text-nx-muted shrink-0" />}
        <span className={clsx('text-[11px] font-mono font-semibold flex-1 truncate', CATEGORY_COLOR[tool.category])}>
          {tool.name}
        </span>
        {SAFETY_ICON[tool.safetyLevel]}
        {tool.callCount > 0 && (
          <span className="text-[9px] text-nx-muted">{tool.callCount}×</span>
        )}
        {tool.safetyLevel !== 'restricted' && (
          <button
            onClick={(e) => { e.stopPropagation(); onCall() }}
            disabled={calling}
            className={clsx(
              'flex items-center gap-1 px-1.5 h-5 rounded text-[10px] transition-colors shrink-0',
              calling
                ? 'bg-nx-border text-nx-muted cursor-not-allowed'
                : 'bg-nx-blue/20 text-nx-blue hover:bg-nx-blue/30',
            )}
          >
            {calling ? <Loader2 size={9} className="animate-spin" /> : <Play size={9} />}
          </button>
        )}
      </div>
      {open && (
        <p className="px-6 pb-2 text-[10px] text-nx-muted leading-relaxed">{tool.description}</p>
      )}
    </div>
  )
}

function ResourceRow({ resource }: { resource: McpResource }) {
  const [open, setOpen] = useState(false)
  return (
    <div className="border-b border-nx-border/50">
      <div
        className="flex items-center gap-2 px-3 py-1.5 cursor-pointer hover:bg-nx-panel-hov transition-colors"
        onClick={() => setOpen((v) => !v)}
      >
        {open ? <ChevronDown size={10} className="text-nx-muted shrink-0" /> : <ChevronRight size={10} className="text-nx-muted shrink-0" />}
        <FileJson size={11} className="text-nx-muted shrink-0" />
        <span className="text-[11px] font-mono text-nx-text-2 flex-1 truncate">{resource.name}</span>
        <span className="text-[9px] text-nx-muted font-mono shrink-0">{resource.contentType.split('/')[1]}</span>
      </div>
      {open && (
        <div className="px-6 pb-2 space-y-1">
          <p className="text-[10px] text-nx-muted">{resource.description}</p>
          <p className="text-[10px] font-mono text-nx-muted/70">{resource.uri}</p>
        </div>
      )}
    </div>
  )
}

export function McpPanel() {
  const { tools, resources, loading, error, noProject, selectedTool, setSelectedTool, callStatus, callResult, safetyPolicy, callTool } =
    useMcp()

  const [activeSection, setActiveSection] = useState<'tools' | 'resources' | 'result'>('tools')

  function handleCall(name: string) {
    setSelectedTool(name)
    setActiveSection('result')
    void callTool(name)
  }

  function renderLoadingOrEmpty(label: string) {
    if (noProject) {
      return (
        <div className="flex flex-col items-center gap-2 py-8 text-[11px] text-nx-muted">
          <FolderOpen size={18} className="text-nx-muted/50" />
          Open a project to view {label}.
        </div>
      )
    }
    if (loading) {
      return (
        <div className="flex items-center justify-center gap-2 py-8 text-[11px] text-nx-muted">
          <Loader2 size={12} className="animate-spin" /> Loading…
        </div>
      )
    }
    if (error) {
      return <p className="px-3 py-4 text-[11px] text-nx-error text-center">{error}</p>
    }
    return null
  }

  return (
    <div className="flex flex-col h-full overflow-hidden">
      {/* Header */}
      <div className="flex items-center gap-2 px-3 h-9 border-b border-nx-border shrink-0">
        <Bot size={13} className="text-nx-blue" />
        <span className="text-xs font-semibold text-nx-text-2 uppercase tracking-wider flex-1">
          MCP / AI Agent
        </span>
        <ShieldCheck size={12} className="text-nx-success" />
      </div>

      {/* Safety policy badge */}
      <div className="flex items-center gap-2 px-3 py-1.5 bg-nx-success/5 border-b border-nx-border shrink-0">
        <ShieldCheck size={10} className="text-nx-success shrink-0" />
        <span className="text-[10px] text-nx-muted">
          Path traversal blocked · Command exec blocked
        </span>
        <span className="text-[10px] text-nx-success ml-auto font-medium">Safe</span>
      </div>

      {/* Section tabs */}
      <div className="flex border-b border-nx-border shrink-0">
        {(['tools', 'resources', 'result'] as const).map((tab) => (
          <button
            key={tab}
            onClick={() => setActiveSection(tab)}
            className={clsx(
              'flex-1 h-7 text-[11px] capitalize transition-colors',
              activeSection === tab
                ? 'text-nx-blue border-b-2 border-nx-blue'
                : 'text-nx-muted hover:text-nx-text-2',
            )}
          >
            {tab === 'result' ? 'Last Result' : tab}
          </button>
        ))}
      </div>

      {/* Tools section */}
      {activeSection === 'tools' && (
        <div className="flex-1 overflow-y-auto">
          {renderLoadingOrEmpty('MCP tools') ?? (
            <>
              <p className="px-3 py-1.5 text-[10px] text-nx-muted uppercase tracking-wider border-b border-nx-border/50">
                {tools.length} tools registered
              </p>
              {tools.length === 0 && (
                <p className="px-3 py-4 text-[11px] text-nx-muted text-center">No MCP tools found.</p>
              )}
              {tools.map((tool) => (
                <ToolRow
                  key={tool.name}
                  tool={tool}
                  calling={callStatus === 'calling' && selectedTool === tool.name}
                  onCall={() => handleCall(tool.name)}
                />
              ))}
            </>
          )}
        </div>
      )}

      {/* Resources section */}
      {activeSection === 'resources' && (
        <div className="flex-1 overflow-y-auto">
          {renderLoadingOrEmpty('MCP resources') ?? (
            <>
              <p className="px-3 py-1.5 text-[10px] text-nx-muted uppercase tracking-wider border-b border-nx-border/50">
                {resources.length} resources exposed
              </p>
              {resources.length === 0 && (
                <p className="px-3 py-4 text-[11px] text-nx-muted text-center">No resources found.</p>
              )}
              {resources.map((r) => (
                <ResourceRow key={r.uri} resource={r} />
              ))}
            </>
          )}
        </div>
      )}

      {/* Last result section */}
      {activeSection === 'result' && (
        <div className="flex-1 overflow-y-auto p-3">
          {callStatus === 'idle' && !callResult && (
            <p className="text-[11px] text-nx-muted">Call a tool to see its result here.</p>
          )}
          {callStatus === 'calling' && (
            <div className="flex items-center gap-2 text-[11px] text-nx-muted">
              <Loader2 size={12} className="animate-spin" />
              Calling {selectedTool}…
            </div>
          )}
          {callStatus === 'success' && callResult && (
            <div className="space-y-2">
              <div className="flex items-center gap-1.5 text-[11px] text-nx-success">
                <CheckCircle2 size={11} /> {selectedTool}
              </div>
              <pre className="text-[10px] font-mono text-nx-text-2 bg-nx-bg rounded p-2 overflow-x-auto border border-nx-border">
                {callResult}
              </pre>
            </div>
          )}
          {callStatus === 'error' && callResult && (
            <div className="space-y-2">
              <div className="flex items-center gap-1.5 text-[11px] text-nx-error">
                <XCircle size={11} /> Error
              </div>
              <pre className="text-[10px] font-mono text-nx-error bg-nx-error/10 rounded p-2 overflow-x-auto border border-nx-error/30">
                {callResult}
              </pre>
            </div>
          )}
        </div>
      )}

      {/* Footer */}
      <div className="border-t border-nx-border px-3 py-1.5 flex items-center gap-2 text-[10px] text-nx-muted shrink-0">
        <span>Allowed: {safetyPolicy.allowedCategories.join(', ')}</span>
      </div>
    </div>
  )
}
