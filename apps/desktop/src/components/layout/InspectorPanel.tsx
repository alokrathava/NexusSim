import { X, ChevronDown, ChevronRight } from 'lucide-react'
import { useState } from 'react'
import { useUIStore } from '@/stores/ui-store'

interface SectionProps {
  title: string
  children: React.ReactNode
  defaultOpen?: boolean
}

function Section({ title, children, defaultOpen = true }: SectionProps) {
  const [open, setOpen] = useState(defaultOpen)
  return (
    <div className="border-b border-nx-border">
      <button
        onClick={() => setOpen(!open)}
        className="flex items-center gap-1.5 w-full px-3 h-7 text-2xs font-semibold uppercase tracking-widest text-nx-muted hover:text-nx-text-2 transition-colors select-none"
      >
        {open ? <ChevronDown size={11} /> : <ChevronRight size={11} />}
        {title}
      </button>
      {open && <div className="px-3 pb-3">{children}</div>}
    </div>
  )
}

interface PropRowProps {
  label: string
  value: string
  editable?: boolean
}

function PropRow({ label, value, editable = false }: PropRowProps) {
  return (
    <div className="flex items-center gap-2 py-0.5">
      <span className="w-24 shrink-0 text-nx-muted text-xs">{label}</span>
      {editable ? (
        <input
          defaultValue={value}
          className="flex-1 bg-nx-panel border border-nx-border rounded px-1.5 py-0.5 text-xs text-nx-text focus:outline-none focus:border-nx-blue"
        />
      ) : (
        <span className="flex-1 text-xs text-nx-text font-mono truncate">{value}</span>
      )}
    </div>
  )
}

function InspectorContent() {
  return (
    <div className="flex-1 overflow-y-auto">
      <Section title="Selection">
        <div className="text-xs text-nx-muted py-1">No component selected.</div>
        <div className="text-xs text-nx-text-2 py-1">
          Click a component on the canvas to inspect its properties.
        </div>
      </Section>

      <Section title="Component Properties" defaultOpen={false}>
        <PropRow label="ID" value="esp32_1" />
        <PropRow label="Type" value="boards.esp32-devkit" />
        <PropRow label="Name" value="ESP32 Main" editable />
        <PropRow label="Position" value="(120, 80)" />
      </Section>

      <Section title="Electrical" defaultOpen={false}>
        <PropRow label="VCC" value="3.3 V" />
        <PropRow label="Current" value="~80 mA" />
        <PropRow label="GPIO" value="38 pins" />
      </Section>

      <Section title="Physical" defaultOpen={false}>
        <PropRow label="Zone" value="Middle Layer" />
        <PropRow label="Size" value="58 × 28 mm" />
        <PropRow label="Weight" value="~8 g" />
      </Section>

      <Section title="Simulation State" defaultOpen={false}>
        <PropRow label="Status" value="Idle" />
        <PropRow label="Uptime" value="0 ms" />
        <PropRow label="GPIO Active" value="0" />
      </Section>
    </div>
  )
}

export function InspectorPanel() {
  const { rightPanelOpen, toggleRightPanel } = useUIStore()

  if (!rightPanelOpen) return null

  return (
    <div className="w-[280px] shrink-0 flex flex-col bg-nx-panel border-l border-nx-border overflow-hidden">
      <div className="flex items-center px-3 h-8 shrink-0 border-b border-nx-border">
        <span className="text-2xs font-semibold uppercase tracking-widest text-nx-muted flex-1">
          Inspector
        </span>
        <button
          onClick={toggleRightPanel}
          className="w-5 h-5 flex items-center justify-center rounded text-nx-muted hover:text-nx-text hover:bg-nx-panel-hov transition-colors"
        >
          <X size={12} />
        </button>
      </div>
      <InspectorContent />
    </div>
  )
}
