import { clsx } from 'clsx'
import {
  Play, Pause, Square, RotateCcw, SkipForward,
  AlertCircle, AlertTriangle, Activity, Cpu, Loader2,
  Lightbulb, Radio, Minus, Plus,
} from 'lucide-react'
import { useRuntimeSimulation } from './useRuntimeSimulation'
import type { ComponentRuntimeState, RuntimeState } from './useRuntimeSimulation'
import { useProjectStore } from '@/stores/project-store'

// ── State badge ────────────────────────────────────────────────────────────

const STATE_STYLES: Record<RuntimeState, string> = {
  NotStarted: 'bg-nx-border text-nx-muted',
  Running:    'bg-nx-success/20 text-nx-success',
  Paused:     'bg-nx-warning/20 text-nx-warning',
  Stopped:    'bg-nx-border text-nx-muted',
  Error:      'bg-nx-error/20 text-nx-error',
}

function StateBadge({ state }: { state: RuntimeState }) {
  return (
    <span className={clsx('px-2 h-5 rounded-full text-[10px] font-semibold inline-flex items-center', STATE_STYLES[state])}>
      {state}
    </span>
  )
}

// ── Servo SVG dial ─────────────────────────────────────────────────────────

function ServoDial({ angleDeg }: { angleDeg: number }) {
  const r = 24
  const cx = 32
  const cy = 32
  const rad = ((-90 + angleDeg) * Math.PI) / 180
  const nx_ = cx + r * Math.cos(rad)
  const ny_ = cy + r * Math.sin(rad)
  return (
    <svg width="64" height="64" className="shrink-0">
      <circle cx={cx} cy={cy} r={r} fill="none" stroke="#263241" strokeWidth="4" />
      <circle cx={cx} cy={cy} r={r} fill="none" stroke="#38BDF8" strokeWidth="4"
        strokeDasharray={`${(angleDeg / 180) * Math.PI * r} ${2 * Math.PI * r}`}
        strokeDashoffset={`${(-90 * Math.PI * r) / 180}`}
        strokeLinecap="round"
      />
      <line x1={cx} y1={cy} x2={nx_} y2={ny_} stroke="#38BDF8" strokeWidth="2.5" strokeLinecap="round" />
      <circle cx={cx} cy={cy} r="3" fill="#38BDF8" />
      <text x={cx} y={cy + 14} textAnchor="middle" fontSize="9" fill="#9CA3AF">{angleDeg}°</text>
    </svg>
  )
}

// ── Component state cards ──────────────────────────────────────────────────

function LedCard({ comp }: { comp: ComponentRuntimeState }) {
  const on = comp.led?.on ?? false
  const bright = comp.led?.brightness ?? 0
  return (
    <div className={clsx(
      'rounded border p-3 flex items-center gap-3 transition-all',
      on ? 'border-nx-warning/60 bg-nx-warning/10' : 'border-nx-border bg-nx-bg-2',
    )}>
      <div className={clsx(
        'w-8 h-8 rounded-full border-2 flex items-center justify-center transition-all',
        on
          ? 'bg-nx-warning border-nx-warning shadow-[0_0_12px_#F59E0B]'
          : 'bg-nx-border border-nx-border',
      )}>
        <Lightbulb size={14} className={on ? 'text-nx-bg' : 'text-nx-muted'} />
      </div>
      <div className="flex-1 min-w-0">
        <p className="text-xs font-medium text-nx-text-2">{comp.instanceId}</p>
        <p className="text-[10px] text-nx-muted">LED · {comp.simulationModel}</p>
        <div className="flex items-center gap-2 mt-1">
          <span className={clsx('text-[10px] font-semibold', on ? 'text-nx-warning' : 'text-nx-muted')}>
            {on ? '■ ON' : '□ OFF'}
          </span>
          {on && <span className="text-[10px] text-nx-muted">Brightness: {bright}%</span>}
        </div>
      </div>
    </div>
  )
}

function ServoCard({ comp }: { comp: ComponentRuntimeState }) {
  const angle = comp.servo?.targetAngleDeg ?? 0
  return (
    <div className="rounded border border-nx-border bg-nx-bg-2 p-3 flex items-center gap-3">
      <ServoDial angleDeg={angle} />
      <div className="flex-1 min-w-0">
        <p className="text-xs font-medium text-nx-text-2">{comp.instanceId}</p>
        <p className="text-[10px] text-nx-muted">Servo · {comp.simulationModel}</p>
        <p className="mt-1 font-mono text-nx-blue text-sm font-bold">{angle}°</p>
        <p className="text-[10px] text-nx-muted">Target angle</p>
      </div>
    </div>
  )
}

function UltrasonicCard({ comp }: { comp: ComponentRuntimeState }) {
  const dist = comp.ultrasonic?.distanceCm ?? 0
  const pct = Math.min(100, (dist / 200) * 100)
  return (
    <div className="rounded border border-nx-border bg-nx-bg-2 p-3">
      <div className="flex items-center justify-between mb-2">
        <div>
          <p className="text-xs font-medium text-nx-text-2">{comp.instanceId}</p>
          <p className="text-[10px] text-nx-muted">Ultrasonic · {comp.simulationModel}</p>
        </div>
        <div className="text-right">
          <span className="font-mono text-nx-blue text-xl font-bold">{dist.toFixed(1)}</span>
          <span className="text-nx-muted text-xs ml-1">cm</span>
        </div>
      </div>
      <div className="h-1.5 rounded-full bg-nx-border overflow-hidden">
        <div
          className="h-full rounded-full bg-nx-blue transition-all"
          style={{ width: `${pct}%` }}
        />
      </div>
      <div className="flex justify-between text-[9px] text-nx-muted mt-0.5">
        <span>0 cm</span><span>200 cm</span>
      </div>
    </div>
  )
}

function ButtonCard({ comp }: { comp: ComponentRuntimeState }) {
  const pressed = comp.button?.pressed ?? false
  return (
    <div className={clsx(
      'rounded border p-3 flex items-center gap-3 transition-all',
      pressed ? 'border-nx-info/60 bg-nx-info/10' : 'border-nx-border bg-nx-bg-2',
    )}>
      <div className={clsx(
        'w-8 h-8 rounded border-2 flex items-center justify-center transition-all',
        pressed ? 'bg-nx-info border-nx-info' : 'bg-nx-border border-nx-muted',
      )}>
        <Radio size={14} className={pressed ? 'text-nx-bg' : 'text-nx-muted'} />
      </div>
      <div>
        <p className="text-xs font-medium text-nx-text-2">{comp.instanceId}</p>
        <p className="text-[10px] text-nx-muted">Button · {comp.simulationModel}</p>
        <p className={clsx('text-[10px] font-semibold mt-0.5', pressed ? 'text-nx-info' : 'text-nx-muted')}>
          {pressed ? '▼ Pressed' : '○ Released'}
        </p>
      </div>
    </div>
  )
}

function McuCard({ comp }: { comp: ComponentRuntimeState }) {
  return (
    <div className="rounded border border-nx-border bg-nx-bg-2 p-3 flex items-center gap-3">
      <div className="w-8 h-8 rounded border border-nx-border bg-nx-panel flex items-center justify-center">
        <Cpu size={16} className="text-nx-blue" />
      </div>
      <div>
        <p className="text-xs font-medium text-nx-text-2">{comp.instanceId}</p>
        <p className="text-[10px] text-nx-muted">{comp.simulationModel}</p>
        <p className="text-[10px] text-nx-success mt-0.5">● Active</p>
      </div>
    </div>
  )
}

function ComponentCard({ comp }: { comp: ComponentRuntimeState }) {
  if (!comp.supported) {
    return (
      <div className="rounded border border-nx-border/50 bg-nx-bg-2/50 p-3 opacity-50">
        <p className="text-xs text-nx-muted">{comp.instanceId}</p>
        <p className="text-[10px] text-nx-border">{comp.simulationModel} · not simulated</p>
      </div>
    )
  }
  if (comp.led)        return <LedCard comp={comp} />
  if (comp.servo)      return <ServoCard comp={comp} />
  if (comp.ultrasonic) return <UltrasonicCard comp={comp} />
  if (comp.button)     return <ButtonCard comp={comp} />
  return <McuCard comp={comp} />
}

// ── Sensor injection controls ──────────────────────────────────────────────

interface InjectionControlsProps {
  components: ComponentRuntimeState[]
  onUltrasonic: (id: string, cm: number) => void
  onPressButton: (id: string) => void
  onReleaseButton: (id: string) => void
  onServoAngle: (id: string, deg: number) => void
}

function InjectionControls({
  components,
  onUltrasonic,
  onPressButton,
  onReleaseButton,
  onServoAngle,
}: InjectionControlsProps) {
  const ultrasonics = components.filter((c) => c.ultrasonic)
  const buttons     = components.filter((c) => c.button)
  const servos      = components.filter((c) => c.servo)

  if (!ultrasonics.length && !buttons.length && !servos.length) {
    return (
      <p className="text-[11px] text-nx-muted italic">
        No injectable sensors in this project.
      </p>
    )
  }

  return (
    <div className="flex flex-col gap-4">
      {ultrasonics.map((c) => (
        <div key={c.instanceId}>
          <div className="flex items-center justify-between mb-1">
            <span className="text-[11px] font-medium text-nx-text-2">
              {c.instanceId} — Distance
            </span>
            <span className="font-mono text-xs text-nx-blue">
              {c.ultrasonic!.distanceCm.toFixed(1)} cm
            </span>
          </div>
          <input
            type="range"
            min={0} max={200} step={1}
            value={c.ultrasonic!.distanceCm}
            onChange={(e) => onUltrasonic(c.instanceId, Number(e.target.value))}
            className="w-full accent-sky-400"
          />
          <div className="flex justify-between text-[9px] text-nx-muted mt-0.5">
            <span>0 cm</span><span>200 cm</span>
          </div>
        </div>
      ))}

      {buttons.map((c) => (
        <div key={c.instanceId} className="flex items-center gap-3">
          <span className="text-[11px] font-medium text-nx-text-2 flex-1">{c.instanceId}</span>
          <button
            onPointerDown={() => onPressButton(c.instanceId)}
            onPointerUp={() => onReleaseButton(c.instanceId)}
            onPointerLeave={() => onReleaseButton(c.instanceId)}
            className={clsx(
              'px-3 h-7 rounded text-xs font-medium select-none transition-colors active:scale-95',
              c.button?.pressed
                ? 'bg-nx-info text-nx-bg'
                : 'bg-nx-border text-nx-text-2 hover:bg-nx-panel-hov',
            )}
          >
            {c.button?.pressed ? 'Pressed' : 'Hold to Press'}
          </button>
        </div>
      ))}

      {servos.map((c) => (
        <div key={c.instanceId}>
          <div className="flex items-center justify-between mb-1">
            <span className="text-[11px] font-medium text-nx-text-2">
              {c.instanceId} — Angle
            </span>
            <div className="flex items-center gap-1">
              <button
                onClick={() => onServoAngle(c.instanceId, Math.max(0, (c.servo?.targetAngleDeg ?? 0) - 5))}
                className="w-5 h-5 flex items-center justify-center rounded hover:bg-nx-panel-hov text-nx-muted"
              >
                <Minus size={10} />
              </button>
              <span className="font-mono text-xs text-nx-blue w-10 text-center">
                {c.servo!.targetAngleDeg}°
              </span>
              <button
                onClick={() => onServoAngle(c.instanceId, Math.min(180, (c.servo?.targetAngleDeg ?? 0) + 5))}
                className="w-5 h-5 flex items-center justify-center rounded hover:bg-nx-panel-hov text-nx-muted"
              >
                <Plus size={10} />
              </button>
            </div>
          </div>
          <input
            type="range"
            min={0} max={180} step={1}
            value={c.servo!.targetAngleDeg}
            onChange={(e) => onServoAngle(c.instanceId, Number(e.target.value))}
            className="w-full accent-sky-400"
          />
          <div className="flex justify-between text-[9px] text-nx-muted mt-0.5">
            <span>0°</span><span>90°</span><span>180°</span>
          </div>
        </div>
      ))}
    </div>
  )
}

// ── Main editor ────────────────────────────────────────────────────────────

export function RuntimeSimulationEditor() {
  const activeProjectPath = useProjectStore((s) => s.activeProjectPath)
  const {
    snapshot, state, loading, error,
    start, pause, resume, stop, tick, reset,
    setUltrasonicDistance, pressButton, releaseButton, injectServoAngle,
  } = useRuntimeSimulation(activeProjectPath)

  const isRunning = state === 'Running'
  const isPaused  = state === 'Paused'
  const isStopped = state === 'Stopped' || state === 'NotStarted'

  const components = snapshot?.components ?? []
  const events     = snapshot?.recentEvents ?? []
  const diags      = snapshot?.diagnostics  ?? []

  return (
    <div className="flex-1 flex flex-col min-h-0 bg-nx-bg">

      {/* ── Toolbar ──────────────────────────────────────────────────────── */}
      <div className="flex items-center gap-1.5 px-3 h-10 border-b border-nx-border shrink-0 bg-nx-panel">
        <Activity size={13} className="text-nx-blue" />
        <span className="text-xs font-semibold text-nx-text-2">Runtime Simulation</span>

        <div className="w-px h-4 bg-nx-border mx-1" />

        {/* Start */}
        <button
          onClick={start}
          disabled={isRunning || loading}
          title="Start simulation"
          className={clsx(
            'flex items-center gap-1.5 px-3 h-7 rounded text-xs font-medium transition-colors',
            isStopped && !loading
              ? 'bg-nx-success/20 text-nx-success hover:bg-nx-success/30'
              : 'text-nx-muted bg-nx-border cursor-not-allowed opacity-50',
          )}
        >
          {loading
            ? <><Loader2 size={11} className="animate-spin" /> Starting…</>
            : <><Play size={11} /> Start</>}
        </button>

        {/* Pause / Resume */}
        {isRunning && (
          <button
            onClick={pause}
            title="Pause simulation"
            className="flex items-center gap-1.5 px-3 h-7 rounded text-xs font-medium text-nx-warning bg-nx-warning/10 hover:bg-nx-warning/20 transition-colors"
          >
            <Pause size={11} /> Pause
          </button>
        )}
        {isPaused && (
          <button
            onClick={resume}
            title="Resume simulation"
            className="flex items-center gap-1.5 px-3 h-7 rounded text-xs font-medium text-nx-success bg-nx-success/10 hover:bg-nx-success/20 transition-colors"
          >
            <Play size={11} /> Resume
          </button>
        )}

        {/* Tick */}
        <button
          onClick={() => tick(10)}
          disabled={isStopped}
          title="Advance 10ms"
          className={clsx(
            'flex items-center gap-1.5 px-2 h-7 rounded text-xs transition-colors border border-nx-border',
            !isStopped
              ? 'text-nx-text-2 hover:bg-nx-panel-hov'
              : 'text-nx-muted cursor-not-allowed opacity-40',
          )}
        >
          <SkipForward size={11} /> +10ms
        </button>

        {/* Stop */}
        <button
          onClick={stop}
          disabled={isStopped}
          title="Stop simulation"
          className={clsx(
            'flex items-center gap-1.5 px-2 h-7 rounded text-xs transition-colors border border-nx-border',
            !isStopped
              ? 'text-nx-error hover:bg-nx-error/10'
              : 'text-nx-muted cursor-not-allowed opacity-40',
          )}
        >
          <Square size={11} /> Stop
        </button>

        {/* Reset */}
        <button
          onClick={reset}
          title="Reset simulation"
          className="flex items-center gap-1.5 px-2 h-7 rounded text-xs text-nx-muted hover:text-nx-text-2 hover:bg-nx-panel-hov border border-nx-border transition-colors"
        >
          <RotateCcw size={11} /> Reset
        </button>

        <div className="flex-1" />

        {/* Status */}
        <StateBadge state={state} />
        {snapshot && (
          <>
            <span className="text-[10px] text-nx-muted ml-2">
              Tick <span className="font-mono text-nx-text">{snapshot.currentTick}</span>
            </span>
            <span className="text-[10px] text-nx-muted ml-2">
              <span className="font-mono text-nx-text">{snapshot.elapsedMs}</span> ms
            </span>
          </>
        )}
      </div>

      {/* ── Error banner ─────────────────────────────────────────────────── */}
      {error && (
        <div className="flex items-center gap-2 px-4 py-2 bg-nx-error/10 border-b border-nx-error/30 text-xs text-nx-error shrink-0">
          <AlertCircle size={12} /> {error}
        </div>
      )}

      {/* ── Not-started empty state ───────────────────────────────────────── */}
      {state === 'NotStarted' && !loading && (
        <div className="flex-1 flex flex-col items-center justify-center gap-4 text-nx-muted select-none">
          <div
            className="absolute inset-0 opacity-[0.025] pointer-events-none"
            style={{
              backgroundImage: 'radial-gradient(circle, #38BDF8 1px, transparent 1px)',
              backgroundSize: '24px 24px',
            }}
          />
          <Activity size={36} className="text-nx-border relative" />
          <div className="relative text-center">
            <p className="text-sm font-medium text-nx-muted">Simulation not started</p>
            <p className="text-xs text-nx-border mt-1">Press Start to run the virtual hardware.</p>
          </div>
          <button
            onClick={start}
            className="relative flex items-center gap-2 px-6 h-9 rounded text-sm font-medium bg-nx-success/20 text-nx-success hover:bg-nx-success/30 transition-colors"
          >
            <Play size={14} /> Start Simulation
          </button>
        </div>
      )}

      {/* ── Main content ─────────────────────────────────────────────────── */}
      {state !== 'NotStarted' && (
        <div className="flex-1 flex min-h-0 overflow-hidden">

          {/* Left: Component state cards */}
          <div className="flex-1 overflow-auto p-4 flex flex-col gap-3 border-r border-nx-border">
            <h3 className="text-[10px] font-semibold text-nx-muted uppercase tracking-wider shrink-0">
              Virtual Component State
            </h3>
            {components.length === 0 && (
              <p className="text-xs text-nx-muted italic">No components loaded.</p>
            )}
            {components.map((c) => (
              <ComponentCard key={c.instanceId} comp={c} />
            ))}

            {/* Runtime diagnostics */}
            {diags.length > 0 && (
              <div className="mt-2">
                <h3 className="text-[10px] font-semibold text-nx-muted uppercase tracking-wider mb-2">
                  Runtime Diagnostics
                </h3>
                {diags.map((d, i) => (
                  <div
                    key={i}
                    className={clsx(
                      'flex items-start gap-2 rounded border p-2 text-xs mb-1.5',
                      d.severity === 'error'
                        ? 'border-nx-error/40 bg-nx-error/5 text-nx-error'
                        : d.severity === 'warning'
                          ? 'border-nx-warning/40 bg-nx-warning/5 text-nx-warning'
                          : 'border-nx-info/40 bg-nx-info/5 text-nx-info',
                    )}
                  >
                    <AlertTriangle size={11} className="shrink-0 mt-0.5" />
                    <span>{d.message}</span>
                  </div>
                ))}
              </div>
            )}
          </div>

          {/* Right: Sensor injection + events */}
          <div className="w-64 shrink-0 flex flex-col overflow-hidden">

            {/* Sensor injection */}
            <div className="flex-1 overflow-auto p-4 border-b border-nx-border">
              <h3 className="text-[10px] font-semibold text-nx-muted uppercase tracking-wider mb-3">
                Sensor Injection
              </h3>
              <InjectionControls
                components={components}
                onUltrasonic={setUltrasonicDistance}
                onPressButton={pressButton}
                onReleaseButton={releaseButton}
                onServoAngle={injectServoAngle}
              />
            </div>

            {/* Events log */}
            <div className="h-[180px] shrink-0 flex flex-col overflow-hidden">
              <div className="flex items-center gap-1.5 px-3 py-1.5 border-b border-nx-border bg-nx-bg-2 shrink-0">
                <Activity size={11} className="text-nx-muted" />
                <span className="text-[10px] font-semibold text-nx-muted uppercase tracking-wide">Runtime Events</span>
              </div>
              <div className="flex-1 overflow-auto font-mono text-[10px] p-2 space-y-0.5">
                {events.length === 0 && (
                  <p className="text-nx-muted italic">No events yet.</p>
                )}
                {[...events].reverse().map((ev, i) => (
                  <div key={i} className="flex gap-2">
                    <span className="text-nx-muted shrink-0">[{ev.tick}]</span>
                    <span className="text-nx-text-2">{ev.detail}</span>
                  </div>
                ))}
              </div>
            </div>
          </div>
        </div>
      )}

      {/* ── Status bar ───────────────────────────────────────────────────── */}
      <div className="flex items-center gap-4 px-3 h-6 border-t border-nx-border shrink-0 bg-nx-panel text-[10px]">
        <span className="text-nx-muted">
          {components.filter((c) => c.supported).length} simulated ·{' '}
          {components.filter((c) => !c.supported).length} not supported
        </span>
        <div className="flex-1" />
        <span className="text-nx-muted opacity-50">
          Simulation state from C++ SimulationRuntime
        </span>
      </div>
    </div>
  )
}
