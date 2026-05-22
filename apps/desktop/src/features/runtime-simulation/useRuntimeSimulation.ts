import { useCallback, useEffect, useRef, useState } from 'react'
import * as cmds from '@/services/daemon/daemonCommands'
import type {
  RuntimeSnapshot,
  RuntimeState,
  ComponentRuntimeState,
  RuntimeEvent,
  RuntimeDiagnostic,
} from '@/services/daemon/daemonTypes'

export interface UseRuntimeSimulationResult {
  snapshot: RuntimeSnapshot | null
  state: RuntimeState
  loading: boolean
  error: string | null
  start: () => void
  pause: () => void
  resume: () => void
  stop: () => void
  tick: (ms?: number) => void
  reset: () => void
  setUltrasonicDistance: (instanceId: string, cm: number) => void
  pressButton: (instanceId: string) => void
  releaseButton: (instanceId: string) => void
  injectServoAngle: (instanceId: string, deg: number) => void
  sensorOverrides: SensorOverrides
}

export interface SensorOverrides {
  ultrasonicCm: Record<string, number>
  buttonPressed: Record<string, boolean>
  servoAngle: Record<string, number>
}

const DEFAULT_TICK_MS = 10

function mergeSensorOverrides(
  snapshot: RuntimeSnapshot,
  overrides: SensorOverrides,
): RuntimeSnapshot {
  return {
    ...snapshot,
    components: snapshot.components.map((c) => {
      const updated = { ...c }
      if (c.ultrasonic && overrides.ultrasonicCm[c.instanceId] !== undefined) {
        updated.ultrasonic = { distanceCm: overrides.ultrasonicCm[c.instanceId] }
      }
      if (c.button && overrides.buttonPressed[c.instanceId] !== undefined) {
        updated.button = { pressed: overrides.buttonPressed[c.instanceId] }
      }
      if (c.servo && overrides.servoAngle[c.instanceId] !== undefined) {
        updated.servo = { targetAngleDeg: overrides.servoAngle[c.instanceId] }
      }
      return updated
    }),
  }
}

export function useRuntimeSimulation(projectPath: string | null): UseRuntimeSimulationResult {
  const path = projectPath ?? ''
  const [snapshot, setSnapshot] = useState<RuntimeSnapshot | null>(null)
  const [loading, setLoading] = useState(false)
  const [error, setError] = useState<string | null>(null)
  const [sensorOverrides, setSensorOverrides] = useState<SensorOverrides>({
    ultrasonicCm: {},
    buttonPressed: {},
    servoAngle: {},
  })

  const pollingRef = useRef<ReturnType<typeof setInterval> | null>(null)
  const mountedRef = useRef(true)

  useEffect(() => {
    mountedRef.current = true
    return () => {
      mountedRef.current = false
      if (pollingRef.current) clearInterval(pollingRef.current)
    }
  }, [])

  const applyOverrides = useCallback(
    (snap: RuntimeSnapshot) => mergeSensorOverrides(snap, sensorOverrides),
    [sensorOverrides],
  )

  const startPolling = useCallback(() => {
    if (pollingRef.current) clearInterval(pollingRef.current)
    pollingRef.current = setInterval(async () => {
      if (!mountedRef.current) return
      const res = await cmds.runtimeSnapshot(path)
      if (!mountedRef.current) return
      if (res.success && res.data) {
        setSnapshot((prev) => {
          const d = res.data!
          const snap = {
            state: d.state,
            currentTick: d.currentTick,
            elapsedMs: d.elapsedMs,
            components: d.components,
            diagnostics: d.diagnostics,
            recentEvents: d.recentEvents,
          }
          const merged = applyOverrides(snap)
          if (prev?.state === 'Stopped' || prev?.state === 'Error') return prev
          return merged
        })
      }
    }, 800)
  }, [applyOverrides])

  const stopPolling = useCallback(() => {
    if (pollingRef.current) {
      clearInterval(pollingRef.current)
      pollingRef.current = null
    }
  }, [])

  const start = useCallback(() => {
    setLoading(true)
    setError(null)
    void (async () => {
      const res = await cmds.runtimeStart(path)
      if (!mountedRef.current) return
      if (res.success && res.data) {
        setSnapshot(applyOverrides(res.data.snapshot))
        startPolling()
      } else {
        setError(res.errors[0]?.message ?? 'Failed to start runtime')
      }
      setLoading(false)
    })()
  }, [applyOverrides, startPolling])

  const pause = useCallback(() => {
    stopPolling()
    setSnapshot((prev) => prev ? { ...prev, state: 'Paused' } : prev)
  }, [stopPolling])

  const resume = useCallback(() => {
    setSnapshot((prev) => prev ? { ...prev, state: 'Running' } : prev)
    startPolling()
  }, [startPolling])

  const stop = useCallback(() => {
    stopPolling()
    setSnapshot((prev) => prev ? { ...prev, state: 'Stopped' } : prev)
  }, [stopPolling])

  const reset = useCallback(() => {
    stopPolling()
    setSnapshot(null)
    setError(null)
    setSensorOverrides({ ultrasonicCm: {}, buttonPressed: {}, servoAngle: {} })
  }, [stopPolling])

  const tick = useCallback((ms = DEFAULT_TICK_MS) => {
    void (async () => {
      const res = await cmds.runtimeTick(path, ms)
      if (!mountedRef.current) return
      if (res.success && res.data) {
        setSnapshot(applyOverrides(res.data.snapshot))
      }
    })()
  }, [applyOverrides])

  const setUltrasonicDistance = useCallback((instanceId: string, cm: number) => {
    setSensorOverrides((prev) => ({
      ...prev,
      ultrasonicCm: { ...prev.ultrasonicCm, [instanceId]: cm },
    }))
    setSnapshot((prev) =>
      prev
        ? applyOverrides({
            ...prev,
            components: prev.components.map((c) =>
              c.instanceId === instanceId && c.ultrasonic
                ? { ...c, ultrasonic: { distanceCm: cm } }
                : c,
            ),
          })
        : prev,
    )
  }, [applyOverrides])

  const pressButton = useCallback((instanceId: string) => {
    setSensorOverrides((prev) => ({
      ...prev,
      buttonPressed: { ...prev.buttonPressed, [instanceId]: true },
    }))
    setSnapshot((prev) =>
      prev
        ? {
            ...prev,
            components: prev.components.map((c) =>
              c.instanceId === instanceId && c.button
                ? { ...c, button: { pressed: true } }
                : c,
            ),
          }
        : prev,
    )
  }, [])

  const releaseButton = useCallback((instanceId: string) => {
    setSensorOverrides((prev) => ({
      ...prev,
      buttonPressed: { ...prev.buttonPressed, [instanceId]: false },
    }))
    setSnapshot((prev) =>
      prev
        ? {
            ...prev,
            components: prev.components.map((c) =>
              c.instanceId === instanceId && c.button
                ? { ...c, button: { pressed: false } }
                : c,
            ),
          }
        : prev,
    )
  }, [])

  const injectServoAngle = useCallback((instanceId: string, deg: number) => {
    setSensorOverrides((prev) => ({
      ...prev,
      servoAngle: { ...prev.servoAngle, [instanceId]: deg },
    }))
    setSnapshot((prev) =>
      prev
        ? {
            ...prev,
            components: prev.components.map((c) =>
              c.instanceId === instanceId && c.servo
                ? { ...c, servo: { targetAngleDeg: deg } }
                : c,
            ),
          }
        : prev,
    )
  }, [])

  const currentState: RuntimeState = snapshot?.state ?? 'NotStarted'

  return {
    snapshot,
    state: currentState,
    loading,
    error,
    start,
    pause,
    resume,
    stop,
    tick,
    reset,
    setUltrasonicDistance,
    pressButton,
    releaseButton,
    injectServoAngle,
    sensorOverrides,
  }
}

// Re-export types consumed by the editor
export type {
  RuntimeSnapshot,
  RuntimeState,
  ComponentRuntimeState,
  RuntimeEvent,
  RuntimeDiagnostic,
}
