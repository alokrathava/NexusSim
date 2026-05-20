import { clsx } from 'clsx'
import { FileCode2, FolderPlus, SkipForward, Link } from 'lucide-react'
import type { WizardState, FirmwareOption } from '../wizardTypes'

const CODE_TEMPLATES = [
  { value: 'empty',       label: 'Empty file' },
  { value: 'blink',       label: 'Blink (LED toggle loop)' },
  { value: 'serial-hello', label: 'Serial Hello World' },
  { value: 'pio-basic',   label: 'PlatformIO basic structure' },
]

interface OptionCardProps {
  value: FirmwareOption
  current: FirmwareOption
  icon: React.ReactNode
  title: string
  description: string
  onSelect: () => void
}

function OptionCard({ value, current, icon, title, description, onSelect }: OptionCardProps) {
  const selected = value === current
  return (
    <button
      onClick={onSelect}
      className={clsx(
        'w-full flex items-start gap-3 p-3.5 rounded-lg border text-left transition-all',
        selected
          ? 'border-nx-blue bg-nx-blue/5 ring-1 ring-nx-blue/30'
          : 'border-nx-border hover:border-nx-blue/40 hover:bg-nx-panel-hov',
      )}
    >
      <div className={clsx(
        'w-7 h-7 rounded flex items-center justify-center shrink-0 mt-0.5',
        selected ? 'bg-nx-blue/15 text-nx-blue' : 'bg-nx-panel text-nx-muted',
      )}>
        {icon}
      </div>
      <div>
        <p className={clsx('text-xs font-semibold', selected ? 'text-nx-blue' : 'text-nx-text')}>
          {title}
        </p>
        <p className="text-2xs text-nx-muted mt-0.5 leading-relaxed">{description}</p>
      </div>
    </button>
  )
}

function Toggle({ checked, onChange, label }: { checked: boolean; onChange: () => void; label: string }) {
  return (
    <label className="flex items-center gap-2.5 cursor-pointer">
      <input
        type="checkbox"
        checked={checked}
        onChange={onChange}
        className="w-3.5 h-3.5 accent-sky-400 cursor-pointer"
      />
      <span className="text-xs text-nx-text">{label}</span>
    </label>
  )
}

function SelectInput({ value, onChange, options }: {
  value: string
  onChange: (v: string) => void
  options: { value: string; label: string }[]
}) {
  return (
    <select
      value={value}
      onChange={(e) => onChange(e.target.value)}
      className="w-full bg-nx-panel border border-nx-border rounded px-3 py-1.5 text-xs text-nx-text focus:border-nx-blue outline-none transition-colors appearance-none cursor-pointer"
    >
      {options.map((o) => (
        <option key={o.value} value={o.value}>{o.label}</option>
      ))}
    </select>
  )
}

interface Props {
  state: WizardState
  onUpdate: (patch: Partial<WizardState>) => void
}

export function Step4ConfigureFirmware({ state, onUpdate }: Props) {
  return (
    <div className="px-5 py-5">
      <div className="mb-5">
        <h2 className="text-sm font-semibold text-nx-text">Configure Firmware</h2>
        <p className="text-xs text-nx-muted mt-0.5">
          Choose how firmware is set up for this project. You can always add or change this later.
        </p>
      </div>

      <div className="space-y-2.5 mb-5">
        <OptionCard
          value="starter"
          current={state.firmwareOption}
          icon={<FileCode2 size={14} />}
          title="Create Starter Firmware"
          description="Generate a firmware folder with an initial code template and build configuration."
          onSelect={() => onUpdate({ firmwareOption: 'starter' })}
        />
        <OptionCard
          value="empty"
          current={state.firmwareOption}
          icon={<FolderPlus size={14} />}
          title="Create Empty Firmware Folder"
          description="Create the firmware directory structure without any starter code."
          onSelect={() => onUpdate({ firmwareOption: 'empty' })}
        />
        <OptionCard
          value="skip"
          current={state.firmwareOption}
          icon={<SkipForward size={14} />}
          title="Skip Firmware for Now"
          description="Create the project without a firmware folder. Add firmware bindings from the IDE later."
          onSelect={() => onUpdate({ firmwareOption: 'skip' })}
        />
      </div>

      {state.firmwareOption !== 'skip' && (
        <div className="border border-nx-border rounded-lg p-4 space-y-4">
          <p className="text-xs font-semibold text-nx-text-2">Firmware Options</p>

          {state.firmwareOption === 'starter' && (
            <div>
              <label className="text-xs font-medium text-nx-text-2 mb-1 block">Initial Code Template</label>
              <SelectInput
                value={state.initialCodeTemplate}
                onChange={(v) => onUpdate({ initialCodeTemplate: v })}
                options={CODE_TEMPLATES}
              />
            </div>
          )}

          <div className="space-y-2">
            <Toggle
              checked={state.createFirmwareFolder}
              onChange={() => onUpdate({ createFirmwareFolder: !state.createFirmwareFolder })}
              label={`Create firmware/${state.primaryBoard || 'main'}/ folder`}
            />
            <Toggle
              checked={state.bindFirmwareToBoard}
              onChange={() => onUpdate({ bindFirmwareToBoard: !state.bindFirmwareToBoard })}
              label="Bind firmware folder to primary board"
            />
          </div>

          {state.bindFirmwareToBoard && (
            <div className="flex items-center gap-2 text-2xs text-nx-muted">
              <Link size={11} />
              Firmware will be registered as a binding for {
                state.primaryBoard
                  ? BOARDS_LABEL[state.primaryBoard] ?? state.primaryBoard
                  : 'the selected board'
              }.
            </div>
          )}
        </div>
      )}
    </div>
  )
}

const BOARDS_LABEL: Record<string, string> = {
  'esp32-devkit':    'ESP32 DevKit V1',
  'arduino-uno':     'Arduino Uno',
  'arduino-mega':    'Arduino Mega 2560',
  'raspberry-pi-4':  'Raspberry Pi 4',
  'raspberry-pi-0':  'Raspberry Pi Zero 2W',
  'stm32f4':         'STM32F4 Discovery',
}
