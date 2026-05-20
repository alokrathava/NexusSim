import { useState } from 'react'
import { clsx } from 'clsx'
import { CheckCircle2, Cpu, Bot, Wifi, GraduationCap, Server, Zap, Circle } from 'lucide-react'
import { TEMPLATES } from '../templates'
import { TEMPLATE_CATEGORIES, normalizeHardware } from '../wizardTypes'
import type { WizardState, TemplateCategory, TemplateDefinition, SimulationSupport, Difficulty, FirmwareFramework } from '../wizardTypes'

const CATEGORY_ICON: Record<string, React.ReactNode> = {
  'Blank':                <Circle size={13} />,
  'Microcontroller':      <Cpu size={13} />,
  'Embedded Linux / SBC': <Server size={13} />,
  'Robotics':             <Bot size={13} />,
  'IoT Network':          <Wifi size={13} />,
  'Educational / Starter':<GraduationCap size={13} />,
  'Advanced':             <Zap size={13} />,
}

function SimBadge({ support }: { support: SimulationSupport }) {
  return (
    <span className={clsx('text-2xs px-1.5 py-0.5 rounded font-medium', {
      'bg-nx-success/10 text-nx-success': support === 'full',
      'bg-nx-warning/10 text-nx-warning': support === 'partial',
      'bg-nx-panel text-nx-muted':        support === 'none',
    })}>
      {support === 'full' ? 'Full sim' : support === 'partial' ? 'Partial sim' : 'No sim'}
    </span>
  )
}

function DiffBadge({ level }: { level: Difficulty }) {
  return (
    <span className={clsx('text-2xs px-1.5 py-0.5 rounded font-medium', {
      'bg-nx-success/10 text-nx-success': level === 'beginner',
      'bg-nx-warning/10 text-nx-warning': level === 'intermediate',
      'bg-nx-error/10 text-nx-error':     level === 'advanced',
    })}>
      {level.charAt(0).toUpperCase() + level.slice(1)}
    </span>
  )
}

const FW_LABEL: Record<FirmwareFramework, string> = {
  platformio: 'PlatformIO',
  arduino:    'Arduino',
  cmake:      'CMake',
  espidf:     'ESP-IDF',
  none:       'No FW',
}

const FW_CLASS: Record<FirmwareFramework, string> = {
  platformio: 'bg-nx-blue/10 text-nx-blue',
  arduino:    'bg-teal-500/10 text-teal-400',
  cmake:      'bg-orange-500/10 text-orange-400',
  espidf:     'bg-purple-500/10 text-purple-400',
  none:       'bg-nx-panel text-nx-muted',
}

function TemplateCard({
  template, selected, onSelect,
}: {
  template: TemplateDefinition
  selected: boolean
  onSelect: () => void
}) {
  return (
    <div
      onClick={onSelect}
      className={clsx(
        'relative flex flex-col gap-2.5 p-3.5 rounded-lg border cursor-pointer transition-all select-none',
        selected
          ? 'border-nx-blue bg-nx-blue/5 ring-1 ring-nx-blue/30'
          : 'border-nx-border hover:border-nx-blue/40 hover:bg-nx-panel-hov',
      )}
    >
      {selected && (
        <CheckCircle2 size={14} className="absolute top-2.5 right-2.5 text-nx-blue shrink-0" />
      )}

      <div className="flex items-start gap-2.5">
        <div className={clsx(
          'w-7 h-7 rounded flex items-center justify-center shrink-0',
          selected ? 'bg-nx-blue/15 text-nx-blue' : 'bg-nx-panel text-nx-muted',
        )}>
          {CATEGORY_ICON[template.category] ?? <Cpu size={13} />}
        </div>
        <div className="min-w-0 flex-1">
          <p className="text-xs font-semibold text-nx-text leading-tight truncate pr-4">
            {template.name}
          </p>
          <p className="text-2xs text-nx-muted leading-relaxed mt-0.5 line-clamp-2">
            {template.description}
          </p>
        </div>
      </div>

      {template.hardware.length > 0 && (
        <div className="flex flex-wrap gap-1">
          {template.hardware.slice(0, 3).map((hw) => (
            <span key={hw} className="text-2xs px-1.5 py-0.5 rounded bg-nx-panel text-nx-text-2">
              {hw}
            </span>
          ))}
          {template.hardware.length > 3 && (
            <span className="text-2xs px-1.5 py-0.5 rounded bg-nx-panel text-nx-muted">
              +{template.hardware.length - 3}
            </span>
          )}
        </div>
      )}

      <div className="flex items-center gap-1.5 flex-wrap">
        <span className={clsx('text-2xs px-1.5 py-0.5 rounded font-medium', FW_CLASS[template.framework])}>
          {FW_LABEL[template.framework]}
        </span>
        <SimBadge support={template.simulationSupport} />
        <DiffBadge level={template.difficulty} />
      </div>
    </div>
  )
}

interface Props {
  state: WizardState
  onUpdate: (patch: Partial<WizardState>) => void
}

export function Step1SelectTemplate({ state, onUpdate }: Props) {
  const [activeCategory, setActiveCategory] = useState<TemplateCategory | 'All'>('All')

  const filtered = activeCategory === 'All'
    ? TEMPLATES
    : TEMPLATES.filter((t) => t.category === activeCategory)

  function handleSelect(template: TemplateDefinition) {
    onUpdate({
      selectedTemplate: template.id,
      primaryBoard: template.defaultBoard || state.primaryBoard,
      firmwareFramework: template.framework === 'none' ? state.firmwareFramework : template.framework,
      language: template.language,
      hardware: normalizeHardware(template.defaultHardware),
    })
  }

  return (
    <div className="flex flex-col h-full">
      <div className="px-5 pt-5 pb-3 shrink-0">
        <h2 className="text-sm font-semibold text-nx-text">Select Template</h2>
        <p className="text-xs text-nx-muted mt-0.5">Choose a starting point for your NexusSim project.</p>
      </div>

      <div className="flex items-center gap-1 px-5 pb-3 shrink-0 flex-wrap">
        {(['All', ...TEMPLATE_CATEGORIES] as const).map((cat) => (
          <button
            key={cat}
            onClick={() => setActiveCategory(cat)}
            className={clsx(
              'text-xs px-2.5 py-1 rounded transition-colors',
              activeCategory === cat
                ? 'bg-nx-blue/15 text-nx-blue'
                : 'text-nx-muted hover:text-nx-text-2 hover:bg-nx-panel-hov',
            )}
          >
            {cat}
          </button>
        ))}
      </div>

      <div className="flex-1 overflow-y-auto px-5 pb-5">
        <div className="grid grid-cols-3 gap-3">
          {filtered.map((template) => (
            <TemplateCard
              key={template.id}
              template={template}
              selected={state.selectedTemplate === template.id}
              onSelect={() => handleSelect(template)}
            />
          ))}
        </div>
      </div>
    </div>
  )
}
