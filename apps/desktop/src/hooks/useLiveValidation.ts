import { useCallback, useEffect, useRef } from 'react'
import { diagnosticsSummary } from '@/services/daemon/daemonCommands'
import { useUIStore } from '@/stores/ui-store'
import { useDebounce } from './useDebounce'

/**
 * How long (ms) to wait after the last project-path change before
 * re-fetching the diagnostics summary. Prevents daemon spam on rapid
 * canvas or editor mutations.
 */
const VALIDATION_DEBOUNCE_MS = 800

/**
 * Orchestrates debounced live validation for an open project.
 *
 * On first mount and whenever `projectPath` changes (after the debounce
 * window), fetches the diagnostics summary from the daemon and writes it
 * into the global UI store — updating the status bar counters and the
 * activity-bar Problems badge without each panel making its own fetch.
 *
 * Domain-specific validation (electrical, power, physical, network,
 * firmware) is handled internally by each feature hook; this hook only
 * maintains the unified summary counts.
 *
 * Mount this once at the IDE shell level.
 */
export function useLiveValidation(projectPath: string | null): void {
  const setDiagnosticCounts = useUIStore((s) => s.setDiagnosticCounts)
  const debouncedPath = useDebounce(projectPath, VALIDATION_DEBOUNCE_MS)
  const seqRef = useRef(0)

  const run = useCallback(
    async (path: string) => {
      const seq = ++seqRef.current
      try {
        const res = await diagnosticsSummary(path)
        if (seq !== seqRef.current) return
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
        } else {
          setDiagnosticCounts(null)
        }
      } catch {
        if (seq === seqRef.current) setDiagnosticCounts(null)
      }
    },
    [setDiagnosticCounts],
  )

  useEffect(() => {
    if (debouncedPath) {
      void run(debouncedPath)
    } else {
      seqRef.current++
      setDiagnosticCounts(null)
    }
  }, [debouncedPath, run, setDiagnosticCounts])
}
