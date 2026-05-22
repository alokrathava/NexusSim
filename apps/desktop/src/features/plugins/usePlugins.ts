import { useState, useEffect, useCallback } from 'react'
import { listPlugins } from '@/services/daemon/daemonCommands'
import type { PluginSummary } from '@/services/daemon/daemonTypes'
import { useProjectStore } from '@/stores/project-store'

export type PluginStatus = 'enabled' | 'disabled' | 'incompatible' | 'error'
export type CompatStatus = 'compatible' | 'incompatible' | 'unknown'
export type ContribType = 'component' | 'validator' | 'simulation' | 'ui'

export interface PluginContribution {
  type: ContribType
  id: string
  name: string
}

export interface Plugin {
  id: string
  name: string
  version: string
  description: string
  author: string
  status: PluginStatus
  compatibilityStatus: CompatStatus
  nexusSimVersion: string
  contributions: PluginContribution[]
  path?: string
  license: string
}

function mapSummaryToPlugin(s: PluginSummary): Plugin {
  return {
    id: s.pluginId,
    name: s.displayName ?? s.pluginId,
    version: s.version ?? 'unknown',
    description: '',
    author: s.publisher ?? 'Unknown',
    status: s.enabled ? 'enabled' : 'disabled',
    compatibilityStatus: 'compatible',
    nexusSimVersion: '*',
    contributions: [],
    path: s.localPath,
    license: 'Unknown',
  }
}

export function usePlugins() {
  const projectPath = useProjectStore((s) => s.activeProjectPath)
  const [plugins, setPlugins] = useState<Plugin[]>([])
  const [loading, setLoading] = useState(false)
  const [error, setError] = useState<string | null>(null)
  const [selectedId, setSelectedId] = useState<string | null>(null)
  const [search, setSearch] = useState('')

  const load = useCallback(async () => {
    if (!projectPath) {
      setPlugins([])
      setLoading(false)
      setError(null)
      return
    }
    setLoading(true)
    setError(null)
    const res = await listPlugins(projectPath)
    if (res.success && res.data) {
      const mapped = (res.data.plugins ?? []).map(mapSummaryToPlugin)
      setPlugins(mapped)
      setSelectedId((prev) => (mapped.find((p) => p.id === prev) ? prev : null))
    } else if (!res.success) {
      setError(res.errors[0]?.message ?? 'Failed to load plugins.')
      setPlugins([])
    }
    setLoading(false)
  }, [projectPath])

  useEffect(() => { void load() }, [load])

  const selectedPlugin = plugins.find((p) => p.id === selectedId) ?? null

  const filtered = search
    ? plugins.filter(
        (p) =>
          p.name.toLowerCase().includes(search.toLowerCase()) ||
          p.author.toLowerCase().includes(search.toLowerCase()) ||
          p.id.toLowerCase().includes(search.toLowerCase()),
      )
    : plugins

  function togglePlugin(id: string) {
    setPlugins((prev) =>
      prev.map((p) =>
        p.id === id && p.compatibilityStatus !== 'incompatible'
          ? { ...p, status: p.status === 'enabled' ? 'disabled' : 'enabled' }
          : p,
      ),
    )
  }

  return {
    plugins: filtered,
    allPlugins: plugins,
    loading,
    error,
    noProject: !projectPath,
    selectedId,
    setSelectedId,
    selectedPlugin,
    search,
    setSearch,
    togglePlugin,
    reload: load,
  }
}
