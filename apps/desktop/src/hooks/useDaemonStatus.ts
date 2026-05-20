import { useEffect } from 'react'
import { daemonHealth, daemonEngines } from '@/services/daemon/daemonCommands'
import { useUIStore } from '@/stores/ui-store'

/**
 * Fetches daemon health and engine status once on mount, then writes the
 * result into the global UI store so every panel can reflect live data
 * without making independent fetch calls.
 *
 * Mount this once at the IDE shell level.
 */
export function useDaemonStatus(): void {
  const setDaemonStatus = useUIStore((s) => s.setDaemonStatus)

  useEffect(() => {
    let cancelled = false

    async function check() {
      setDaemonStatus('checking')
      try {
        const [healthRes, enginesRes] = await Promise.all([
          daemonHealth(),
          daemonEngines(),
        ])
        if (cancelled) return

        const health = healthRes.data
        const engines = enginesRes.data

        const readyCount = engines?.engines.filter((e) => e.state === 'Ready').length ?? 0
        const totalCount = engines?.engines.length ?? 0
        const daemonOk = health?.status === 'ok'

        const status =
          daemonOk && readyCount === totalCount && totalCount > 0 ? 'ready'
          : daemonOk ? 'degraded'
          : 'unavailable'

        setDaemonStatus(status, readyCount, totalCount)
      } catch {
        if (!cancelled) setDaemonStatus('unavailable', 0, 0)
      }
    }

    void check()
    return () => { cancelled = true }
  }, [setDaemonStatus])
}
