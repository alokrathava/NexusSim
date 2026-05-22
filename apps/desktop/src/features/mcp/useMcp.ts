import { useState, useEffect, useCallback } from 'react'
import { mcpListTools, mcpListResources, mcpCall } from '@/services/daemon/daemonCommands'
import type {
  McpTool as DaemonMcpTool,
  McpResource as DaemonMcpResource,
  McpCallData,
} from '@/services/daemon/daemonTypes'
import { useProjectStore } from '@/stores/project-store'

export type McpSafetyLevel = 'read-only' | 'mutating' | 'restricted'
export type McpCategory = 'project' | 'simulation' | 'diagnostics' | 'registry' | 'ai'
export type McpCallStatus = 'idle' | 'calling' | 'success' | 'error'

export interface McpTool {
  name: string
  description: string
  category: McpCategory
  safetyLevel: McpSafetyLevel
  callCount: number
}

export interface McpResource {
  uri: string
  name: string
  description: string
  contentType: 'application/json' | 'text/plain'
}

// ── Mapping helpers ───────────────────────────────────────────────────────────

function inferCategory(name: string): McpCategory {
  const n = name.toLowerCase()
  if (n.includes('simulation') || n.includes('runtime') || n.includes('gpio') || n.includes('sensor')) return 'simulation'
  if (n.includes('diagnostic') || n.includes('problem')) return 'diagnostics'
  if (n.includes('component') || n.includes('registry')) return 'registry'
  if (n.includes('ai') || n.includes('infer')) return 'ai'
  return 'project'
}

function inferSafetyLevel(name: string): McpSafetyLevel {
  const n = name.toLowerCase()
  if (/^(set|write|create|update|delete|add)_/.test(n)) return 'mutating'
  if (/^(build|run|execute|call)_/.test(n)) return 'restricted'
  return 'read-only'
}

function nameFromUri(uri: string): string {
  return uri
    .replace('nexussim://', '')
    .split('/')
    .map((s) => s.charAt(0).toUpperCase() + s.slice(1).replace(/-/g, ' '))
    .join(' / ')
}

function mapDaemonTool(t: DaemonMcpTool): McpTool {
  return {
    name: t.name,
    description: t.description,
    category: inferCategory(t.name),
    safetyLevel: inferSafetyLevel(t.name),
    callCount: 0,
  }
}

function mapDaemonResource(r: DaemonMcpResource): McpResource {
  return {
    uri: r.uri,
    name: nameFromUri(r.uri),
    description: r.description,
    contentType: 'application/json',
  }
}

// ── Hook ─────────────────────────────────────────────────────────────────────

export function useMcp() {
  const projectPath = useProjectStore((s) => s.activeProjectPath)
  const [tools, setTools] = useState<McpTool[]>([])
  const [resources, setResources] = useState<McpResource[]>([])
  const [loading, setLoading] = useState(false)
  const [error, setError] = useState<string | null>(null)
  const [selectedTool, setSelectedTool] = useState<string | null>(null)
  const [callStatus, setCallStatus] = useState<McpCallStatus>('idle')
  const [callResult, setCallResult] = useState<string | null>(null)
  const [safetyPolicy] = useState({
    pathTraversalBlocked: true,
    commandExecutionBlocked: true,
    allowedCategories: ['project', 'simulation', 'diagnostics', 'registry'] as McpCategory[],
  })

  useEffect(() => {
    if (!projectPath) {
      setTools([])
      setResources([])
      setError(null)
      setLoading(false)
      return
    }

    setLoading(true)
    setError(null)

    void Promise.all([
      mcpListTools(projectPath),
      mcpListResources(projectPath),
    ]).then(([toolsRes, resourcesRes]) => {
      if (toolsRes.success && toolsRes.data) {
        setTools(toolsRes.data.tools.map(mapDaemonTool))
      } else if (!toolsRes.success) {
        setError(toolsRes.errors[0]?.message ?? 'Failed to load MCP tools.')
      }
      if (resourcesRes.success && resourcesRes.data) {
        setResources(resourcesRes.data.resources.map(mapDaemonResource))
      }
      setLoading(false)
    })
  }, [projectPath])

  const callTool = useCallback(
    async (name: string) => {
      const tool = tools.find((t) => t.name === name)
      if (!tool) return
      if (tool.safetyLevel === 'restricted') {
        setCallResult('{"error": "Tool is restricted. Cannot be called directly from the MCP panel."}')
        setCallStatus('error')
        return
      }

      setCallStatus('calling')
      setCallResult(null)

      const res = await mcpCall(projectPath ?? '', name, '{}')

      if (res.success) {
        // In mock/JSON mode res.data has a content field; in live text mode res.data is the raw string.
        const raw = res.data as unknown
        const content =
          raw && typeof raw === 'object' && 'content' in raw
            ? String((raw as McpCallData).content)
            : String(raw ?? '')
        let formatted = content
        try { formatted = JSON.stringify(JSON.parse(content), null, 2) } catch { /* not JSON */ }
        setCallResult(formatted)
        setCallStatus('success')
        setTools((prev) =>
          prev.map((t) => (t.name === name ? { ...t, callCount: t.callCount + 1 } : t)),
        )
      } else {
        setCallResult(res.errors[0]?.message ?? 'Tool call failed.')
        setCallStatus('error')
      }
    },
    [tools, projectPath],
  )

  return {
    tools,
    resources,
    loading,
    error,
    noProject: !projectPath,
    selectedTool,
    setSelectedTool,
    callStatus,
    callResult,
    safetyPolicy,
    callTool,
  }
}
