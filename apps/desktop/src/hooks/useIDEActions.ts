import { useCallback, useState } from 'react'
import { validateAll, runtimeStart } from '@/services/daemon/daemonCommands'
import { useUIStore } from '@/stores/ui-store'
import { useProjectStore } from '@/stores/project-store'

export interface IDEActionsState {
  /** True while a validate-all call is in flight. */
  validating: boolean
  /** True when the runtime is in Running state. */
  runningSimulation: boolean
  /** Run validate-all and push counts to the Problems Panel. */
  validateProject: () => Promise<void>
  /** Start the simulation runtime. */
  startSimulation: () => Promise<void>
  /** Stop the simulation runtime (local state only until daemon stop is wired). */
  stopSimulation: () => void
}

/**
 * Provides IDE-level toolbar and menu actions.
 *
 * Components should call these rather than invoking daemon commands directly,
 * keeping all daemon interaction behind the adapter boundary.
 */
export function useIDEActions(): IDEActionsState {
  const setDiagnosticCounts = useUIStore((s) => s.setDiagnosticCounts)
  const setRuntimeStatus = useUIStore((s) => s.setRuntimeStatus)
  const setActiveBottomTab = useUIStore((s) => s.setActiveBottomTab)
  const bottomPanelOpen = useUIStore((s) => s.bottomPanelOpen)
  const toggleBottomPanel = useUIStore((s) => s.toggleBottomPanel)
  const runtimeStatus = useUIStore((s) => s.runtimeStatus)
  const activeProjectPath = useProjectStore((s) => s.activeProjectPath)

  const [validating, setValidating] = useState(false)

  const validateProject = useCallback(async () => {
    if (!activeProjectPath || validating) return
    setValidating(true)
    try {
      const res = await validateAll(activeProjectPath)
      if (res.success && res.data) {
        const d = res.data
        setDiagnosticCounts({
          total: d.total,
          fatal: d.fatal,
          errors: d.errors,
          warnings: d.warnings,
          infos: d.infos,
          hints: d.hints,
          hasBlockers: d.hasBlockers,
        })
      }
    } finally {
      setValidating(false)
      setActiveBottomTab('problems')
      if (!bottomPanelOpen) toggleBottomPanel()
    }
  }, [
    activeProjectPath, validating,
    setDiagnosticCounts, setActiveBottomTab, bottomPanelOpen, toggleBottomPanel,
  ])

  const startSimulation = useCallback(async () => {
    if (!activeProjectPath || runtimeStatus === 'running') return
    setRuntimeStatus('running')
    try {
      await runtimeStart(activeProjectPath)
    } catch {
      setRuntimeStatus('stopped')
    }
  }, [activeProjectPath, runtimeStatus, setRuntimeStatus])

  const stopSimulation = useCallback(() => {
    setRuntimeStatus('stopped')
  }, [setRuntimeStatus])

  return {
    validating,
    runningSimulation: runtimeStatus === 'running',
    validateProject,
    startSimulation,
    stopSimulation,
  }
}
