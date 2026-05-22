import { useState, useEffect, useMemo, useCallback } from 'react'
import { listComponents, showComponent } from '@/services/daemon/daemonCommands'
import type { ComponentSummary, ComponentDetail } from '@/services/daemon/daemonTypes'

// Top-level categories displayed as filter pills.
export const COMPONENT_CATEGORIES = [
  'All',
  'Boards',
  'Sensors',
  'Actuators',
  'Power',
  'Drivers',
  'Network',
  'Displays',
  'Mechanical',
] as const

export type ComponentCategory = (typeof COMPONENT_CATEGORIES)[number]

export interface GroupedComponents {
  category: string
  items: ComponentSummary[]
}

export function useComponentLibrary() {
  const [allComponents, setAllComponents] = useState<ComponentSummary[]>([])
  const [loading, setLoading] = useState(true)
  const [error, setError] = useState<string | null>(null)
  const [searchQuery, setSearchQuery] = useState('')
  const [activeCategory, setActiveCategory] = useState<ComponentCategory>('All')
  const [simOnly, setSimOnly] = useState(false)

  const [selectedId, setSelectedId] = useState<string | null>(null)
  const [selectedDetail, setSelectedDetail] = useState<ComponentDetail | null>(null)
  const [detailLoading, setDetailLoading] = useState(false)

  useEffect(() => {
    setLoading(true)
    setError(null)
    listComponents()
      .then((res) => {
        if (res.success && res.data?.components) {
          setAllComponents(res.data.components)
        } else if (!res.success) {
          setError(res.errors[0]?.message ?? 'Failed to load component library.')
        }
      })
      .finally(() => setLoading(false))
  }, [])

  // Client-side filter: category + search query.
  const filtered = useMemo(() => {
    let result = allComponents

    if (activeCategory !== 'All') {
      result = result.filter((c) => c.category.startsWith(activeCategory))
    }

    if (searchQuery.trim()) {
      const q = searchQuery.trim().toLowerCase()
      result = result.filter(
        (c) =>
          c.name.toLowerCase().includes(q) ||
          c.category.toLowerCase().includes(q) ||
          c.id.toLowerCase().includes(q),
      )
    }

    return result
  }, [allComponents, activeCategory, searchQuery])

  // Group filtered results by top-level category.
  const grouped = useMemo<GroupedComponents[]>(() => {
    const map = new Map<string, ComponentSummary[]>()
    for (const c of filtered) {
      const top = c.category.split('/')[0]
      if (!map.has(top)) map.set(top, [])
      map.get(top)!.push(c)
    }
    return Array.from(map.entries()).map(([category, items]) => ({ category, items }))
  }, [filtered])

  const selectComponent = useCallback(async (id: string) => {
    if (id === selectedId) {
      // Toggle off on second click.
      setSelectedId(null)
      setSelectedDetail(null)
      return
    }
    setSelectedId(id)
    setSelectedDetail(null)
    setDetailLoading(true)
    const res = await showComponent(id)
    if (res.success && res.data?.component) setSelectedDetail(res.data.component)
    setDetailLoading(false)
  }, [selectedId])

  return {
    loading,
    error,
    searchQuery,
    setSearchQuery,
    activeCategory,
    setActiveCategory,
    simOnly,
    setSimOnly,
    filtered,
    grouped,
    selectedId,
    selectedDetail,
    detailLoading,
    selectComponent,
  }
}
