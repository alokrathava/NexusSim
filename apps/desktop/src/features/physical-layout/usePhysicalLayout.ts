import { useCallback, useEffect, useRef, useState } from 'react'
import { readProjectFile } from '@/services/tauriNative'
import type { CenterOfGravity, LayerId, PhysicalPlacement } from './types'

export type PhysicalLayoutLoadState =
  | { status: 'loading' }
  | { status: 'no-project' }
  | { status: 'empty'; message: string }
  | { status: 'error'; message: string }
  | { status: 'loaded' }
  | { status: 'pending-daemon' }

export interface PhysicalLayoutState {
  placements: PhysicalPlacement[]
  cog: CenterOfGravity | null
  activeLayer: LayerId
  setActiveLayer: (id: LayerId) => void
  loadState: PhysicalLayoutLoadState
  reload: () => void
}

const EMPTY_COG: CenterOfGravity = {
  x: 50,
  y: 50,
  quality: 'warning',
  message: 'No placements to compute center of gravity.',
}

// ── Daemon-format type guards ─────────────────────────────────────────────────

interface DaemonPlacement {
  instanceId?: string
  displayName?: string
  componentId?: string
  layer?: string
  x?: number
  y?: number
  w?: number
  h?: number
  color?: string
  isHeatSource?: boolean
}

interface DaemonLayoutFile {
  placements?: DaemonPlacement[]
  cogX?: number
  cogY?: number
  cogQuality?: string
  cogMessage?: string
}

function mapLayerId(raw: string | undefined): LayerId {
  const KNOWN: LayerId[] = ['base', 'middle', 'upper', 'front', 'sides', 'rear']
  const lower = (raw ?? '').toLowerCase() as LayerId
  return KNOWN.includes(lower) ? lower : 'base'
}

function mapDaemonPlacements(raw: DaemonLayoutFile): PhysicalPlacement[] {
  return (raw.placements ?? []).map((p): PhysicalPlacement => ({
    instanceId: p.instanceId ?? 'unknown',
    displayName: p.displayName ?? p.instanceId ?? 'Unknown',
    componentId: p.componentId ?? '',
    layer: mapLayerId(p.layer),
    x: p.x ?? 0,
    y: p.y ?? 0,
    w: p.w ?? 10,
    h: p.h ?? 10,
    color: p.color ?? '#4B5563',
    isHeatSource: p.isHeatSource ?? false,
  }))
}

// ── Hook ─────────────────────────────────────────────────────────────────────

export function usePhysicalLayout(projectPath: string | null): PhysicalLayoutState {
  const [placements, setPlacements] = useState<PhysicalPlacement[]>([])
  const [cog, setCog] = useState<CenterOfGravity | null>(null)
  const [activeLayer, setActiveLayer] = useState<LayerId>('base')
  const [loadState, setLoadState] = useState<PhysicalLayoutLoadState>({ status: 'loading' })
  const seqRef = useRef(0)

  const load = useCallback(async () => {
    if (!projectPath) {
      setLoadState({ status: 'no-project' })
      return
    }

    const seq = ++seqRef.current
    setLoadState({ status: 'loading' })
    setPlacements([])
    setCog(null)

    const content = await readProjectFile(projectPath, 'physical/physical-layout.json')
    if (seq !== seqRef.current) return

    if (content === null) {
      // File not found — check if Tauri is unavailable or file genuinely missing
      setLoadState({ status: 'pending-daemon' })
      return
    }

    let parsed: DaemonLayoutFile
    try {
      parsed = JSON.parse(content) as DaemonLayoutFile
    } catch {
      setLoadState({ status: 'error', message: 'physical-layout.json is not valid JSON.' })
      return
    }

    const mapped = mapDaemonPlacements(parsed)

    if (mapped.length === 0) {
      setLoadState({ status: 'empty', message: 'No component placements in this project yet.' })
      return
    }

    const cogData: CenterOfGravity = {
      x: parsed.cogX ?? 50,
      y: parsed.cogY ?? 50,
      quality: (parsed.cogQuality as CenterOfGravity['quality']) ?? 'unknown',
      message: parsed.cogMessage ?? '',
    }

    setPlacements(mapped)
    setCog(cogData)
    setLoadState({ status: 'loaded' })
  }, [projectPath])

  useEffect(() => { void load() }, [load])

  return {
    placements,
    cog: cog ?? EMPTY_COG,
    activeLayer,
    setActiveLayer,
    loadState,
    reload: load,
  }
}
