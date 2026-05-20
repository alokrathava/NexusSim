import { clsx } from 'clsx'
import { Cpu, Battery, Activity, Radio, Wifi, Layout } from 'lucide-react'
import type { WizardState, TemplateDefinition, HardwareConfig } from '../wizardTypes'

interface SectionDef {
  key: keyof Omit<HardwareConfig, 'physicalPreset'>
  label: string
  icon: React.ReactNode
}

const SECTIONS: SectionDef[] = [
  { key: 'board',     label: 'Board',      icon: <Cpu size={13} /> },
  { key: 'power',     label: 'Power',      icon: <Battery size={13} /> },
  { key: 'actuators', label: 'Actuators',  icon: <Activity size={13} /> },
  { key: 'sensors',   label: 'Sensors',    icon: <Radio size={13} /> },
  { key: 'network',   label: 'Network',    icon: <Wifi size={13} /> },
]

function toggleItem(items: string[], item: string): string[] {
  return items.includes(item) ? items.filter((i) => i !== item) : [...items, item]
}

interface Props {
  state: WizardState
  onUpdate: (patch: Partial<WizardState>) => void
  template: TemplateDefinition | null
}

export function Step3ConfigureHardware({ state, onUpdate, template }: Props) {
  const allEmpty = SECTIONS.every((s) => (state.hardware[s.key]?.length ?? 0) === 0)

  function handleToggle(section: keyof Omit<HardwareConfig, 'physicalPreset'>, item: string) {
    onUpdate({
      hardware: {
        ...state.hardware,
        [section]: toggleItem(state.hardware[section], item),
      },
    })
  }

  function handlePresetToggle() {
    onUpdate({
      hardware: {
        ...state.hardware,
        physicalPreset: state.hardware.physicalPreset ? '' : (template?.defaultHardware.physicalPreset ?? ''),
      },
    })
  }

  return (
    <div className="px-5 py-5">
      <div className="mb-5">
        <h2 className="text-sm font-semibold text-nx-text">Configure Hardware</h2>
        <p className="text-xs text-nx-muted mt-0.5">
          Review and adjust the hardware components for this project. Uncheck anything you don&apos;t need.
        </p>
      </div>

      {allEmpty ? (
        <div className="flex flex-col items-center justify-center py-12 text-center text-nx-muted">
          <Cpu size={28} className="mb-2 opacity-30" />
          <p className="text-xs">No hardware components configured by this template.</p>
          <p className="text-2xs mt-1">Add components from the Hardware Canvas after project creation.</p>
        </div>
      ) : (
        <div className="grid grid-cols-2 gap-4">
          {SECTIONS.map(({ key, label, icon }) => {
            const items = state.hardware[key]
            if (items.length === 0) return null
            return (
              <div key={key} className="border border-nx-border rounded-lg p-3">
                <div className="flex items-center gap-2 mb-2.5">
                  <span className="text-nx-muted">{icon}</span>
                  <span className="text-xs font-semibold text-nx-text-2">{label}</span>
                </div>
                <div className="space-y-1.5">
                  {items.map((item) => (
                    <label key={item} className="flex items-center gap-2.5 cursor-pointer group">
                      <input
                        type="checkbox"
                        checked={state.hardware[key].includes(item)}
                        onChange={() => handleToggle(key, item)}
                        className="w-3.5 h-3.5 accent-sky-400 cursor-pointer"
                      />
                      <span className={clsx(
                        'text-xs transition-colors',
                        state.hardware[key].includes(item) ? 'text-nx-text' : 'text-nx-muted line-through',
                      )}>
                        {item}
                      </span>
                    </label>
                  ))}
                </div>
              </div>
            )
          })}

          {/* Physical Preset */}
          {template?.defaultHardware.physicalPreset && (
            <div className="border border-nx-border rounded-lg p-3">
              <div className="flex items-center gap-2 mb-2.5">
                <span className="text-nx-muted"><Layout size={13} /></span>
                <span className="text-xs font-semibold text-nx-text-2">Physical Layout</span>
              </div>
              <label className="flex items-center gap-2.5 cursor-pointer">
                <input
                  type="checkbox"
                  checked={!!state.hardware.physicalPreset}
                  onChange={handlePresetToggle}
                  className="w-3.5 h-3.5 accent-sky-400 cursor-pointer"
                />
                <span className={clsx(
                  'text-xs transition-colors',
                  state.hardware.physicalPreset ? 'text-nx-text' : 'text-nx-muted line-through',
                )}>
                  {template.defaultHardware.physicalPreset}
                </span>
              </label>
              <p className="text-2xs text-nx-muted mt-2 pl-6">
                Applies a 2D physical chassis preset to the layout canvas.
              </p>
            </div>
          )}
        </div>
      )}

      <p className="text-2xs text-nx-muted mt-5">
        Additional components can be added from the Component Library inside the IDE.
      </p>
    </div>
  )
}
