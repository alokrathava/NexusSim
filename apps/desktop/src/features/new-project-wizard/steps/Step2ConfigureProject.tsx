import { useCallback, useEffect, useState } from 'react'
import { clsx } from 'clsx'
import { AlertCircle, ChevronDown, ChevronRight, FolderOpen } from 'lucide-react'
import { validatePackageId, suggestPackageId } from '../wizardUtils'
import type { WizardState, FirmwareFramework, FirmwareLanguage, SimulationProfile, TemplateDefinition } from '../wizardTypes'
import { pickFolder, isTauriAvailable } from '@/services/tauriNative'

const BOARDS = [
  { value: 'esp32-devkit',    label: 'ESP32 DevKit V1' },
  { value: 'arduino-uno',     label: 'Arduino Uno' },
  { value: 'arduino-mega',    label: 'Arduino Mega 2560' },
  { value: 'raspberry-pi-4',  label: 'Raspberry Pi 4' },
  { value: 'raspberry-pi-0',  label: 'Raspberry Pi Zero 2W' },
  { value: 'stm32f4',         label: 'STM32F4 Discovery' },
]

const FRAMEWORKS: { value: FirmwareFramework; label: string }[] = [
  { value: 'platformio', label: 'PlatformIO' },
  { value: 'arduino',    label: 'Arduino IDE' },
  { value: 'cmake',      label: 'CMake / Baremetal' },
  { value: 'espidf',     label: 'ESP-IDF' },
  { value: 'none',       label: 'None' },
]

const LANGUAGES: { value: FirmwareLanguage; label: string }[] = [
  { value: 'cpp',        label: 'C / C++' },
  { value: 'python',     label: 'Python' },
  { value: 'micropython',label: 'MicroPython' },
]

const SIM_PROFILES: { value: SimulationProfile; label: string; desc: string }[] = [
  { value: 'default', label: 'Default',          desc: 'Standard GPIO + sensor simulation' },
  { value: 'minimal', label: 'Minimal',           desc: 'GPIO state only, no sensor models' },
  { value: 'full',    label: 'Full Hardware',     desc: 'All sensors, power, thermal, network' },
]

function FieldLabel({ children, htmlFor }: { children: React.ReactNode; htmlFor?: string }) {
  return (
    <label htmlFor={htmlFor} className="text-xs font-medium text-nx-text-2 mb-1 block">
      {children}
    </label>
  )
}

function TextInput({
  id, value, onChange, placeholder, error, mono,
}: {
  id?: string
  value: string
  onChange: (v: string) => void
  placeholder?: string
  error?: string
  mono?: boolean
}) {
  return (
    <div>
      <input
        id={id}
        type="text"
        value={value}
        onChange={(e) => onChange(e.target.value)}
        placeholder={placeholder}
        className={clsx(
          'w-full bg-nx-panel border rounded px-3 py-1.5 text-xs outline-none transition-colors',
          mono && 'font-mono',
          error
            ? 'border-nx-error/60 focus:border-nx-error text-nx-text'
            : 'border-nx-border focus:border-nx-blue text-nx-text placeholder:text-nx-muted',
        )}
      />
      {error && (
        <p className="flex items-center gap-1 text-2xs text-nx-error mt-1">
          <AlertCircle size={10} />
          {error}
        </p>
      )}
    </div>
  )
}

function SelectInput<T extends string>({
  id, value, onChange, options,
}: {
  id?: string
  value: T
  onChange: (v: T) => void
  options: { value: T; label: string }[]
}) {
  return (
    <select
      id={id}
      value={value}
      onChange={(e) => onChange(e.target.value as T)}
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
  template: TemplateDefinition | null
}

export function Step2ConfigureProject({ state, onUpdate, template }: Props) {
  const [pkgTouched, setPkgTouched] = useState(false)
  const [advancedOpen, setAdvancedOpen] = useState(false)
  const [pickingFolder, setPickingFolder] = useState(false)
  const tauriAvailable = isTauriAvailable()

  const handleBrowse = useCallback(async () => {
    setPickingFolder(true)
    try {
      const folder = await pickFolder()
      if (folder) onUpdate({ projectLocation: folder })
    } finally {
      setPickingFolder(false)
    }
  }, [onUpdate])

  useEffect(() => {
    if (!pkgTouched && state.projectName) {
      onUpdate({ packageId: suggestPackageId(state.projectName) })
    }
  }, [state.projectName, pkgTouched, onUpdate])

  const pkgError = pkgTouched && state.packageId && !validatePackageId(state.packageId)
    ? 'Use reverse-domain format: com.company.project (lowercase letters, numbers, underscores)'
    : undefined

  const nameError = state.projectName.trim() === '' && state.projectName !== ''
    ? 'Project name cannot be blank'
    : undefined

  return (
    <div className="px-5 py-5 space-y-5">
      <div>
        <h2 className="text-sm font-semibold text-nx-text">Configure Project</h2>
        <p className="text-xs text-nx-muted mt-0.5">
          {template ? `Template: ${template.name}` : 'Set up your project details.'}
        </p>
      </div>

      <div className="grid grid-cols-2 gap-4">
        {/* Project Name */}
        <div>
          <FieldLabel htmlFor="proj-name">Project Name</FieldLabel>
          <TextInput
            id="proj-name"
            value={state.projectName}
            onChange={(v) => onUpdate({ projectName: v })}
            placeholder="Smart Robot Car"
            error={nameError}
          />
        </div>

        {/* Package ID */}
        <div>
          <FieldLabel htmlFor="pkg-id">
            Package ID{' '}
            <span className="font-normal text-nx-muted">(reverse-domain)</span>
          </FieldLabel>
          <TextInput
            id="pkg-id"
            value={state.packageId}
            onChange={(v) => { setPkgTouched(true); onUpdate({ packageId: v }) }}
            placeholder="io.revax.smartrobotcar"
            error={pkgError ?? undefined}
            mono
          />
        </div>

        {/* Project Location */}
        <div className="col-span-2">
          <FieldLabel htmlFor="proj-loc">Project Location</FieldLabel>
          <div className="flex gap-2">
            <TextInput
              id="proj-loc"
              value={state.projectLocation}
              onChange={(v) => onUpdate({ projectLocation: v })}
              placeholder="D:/Projects/NexusSim"
              mono
            />
            <button
              className={clsx(
                'flex items-center gap-1.5 px-3 py-1.5 rounded border border-nx-border text-xs transition-colors shrink-0',
                tauriAvailable && !pickingFolder
                  ? 'text-nx-text-2 hover:text-nx-text hover:bg-nx-panel-hov'
                  : 'text-nx-muted cursor-not-allowed opacity-50',
              )}
              title={tauriAvailable ? 'Browse for folder' : 'Folder picker requires the NexusSim desktop app'}
              disabled={!tauriAvailable || pickingFolder}
              onClick={() => { void handleBrowse() }}
            >
              <FolderOpen size={13} />
              {pickingFolder ? 'Picking…' : 'Browse'}
            </button>
          </div>
        </div>

        {/* Primary Board */}
        <div>
          <FieldLabel htmlFor="board">Primary Board</FieldLabel>
          <SelectInput
            id="board"
            value={state.primaryBoard}
            onChange={(v) => onUpdate({ primaryBoard: v })}
            options={BOARDS}
          />
        </div>

        {/* Firmware Framework */}
        <div>
          <FieldLabel htmlFor="framework">Firmware Framework</FieldLabel>
          <SelectInput
            id="framework"
            value={state.firmwareFramework}
            onChange={(v) => onUpdate({ firmwareFramework: v as FirmwareFramework })}
            options={FRAMEWORKS}
          />
        </div>

        {/* Language */}
        <div>
          <FieldLabel htmlFor="lang">Language</FieldLabel>
          <SelectInput
            id="lang"
            value={state.language}
            onChange={(v) => onUpdate({ language: v as FirmwareLanguage })}
            options={LANGUAGES}
          />
        </div>

        {/* Simulation Profile */}
        <div>
          <FieldLabel htmlFor="sim-profile">Simulation Profile</FieldLabel>
          <SelectInput
            id="sim-profile"
            value={state.simulationProfile}
            onChange={(v) => onUpdate({ simulationProfile: v as SimulationProfile })}
            options={SIM_PROFILES}
          />
          <p className="text-2xs text-nx-muted mt-1">
            {SIM_PROFILES.find((p) => p.value === state.simulationProfile)?.desc}
          </p>
        </div>
      </div>

      {/* Advanced */}
      <div className="border border-nx-border rounded">
        <button
          onClick={() => setAdvancedOpen((o) => !o)}
          className="flex items-center gap-2 w-full px-3 py-2 text-xs text-nx-muted hover:text-nx-text-2 transition-colors"
        >
          {advancedOpen ? <ChevronDown size={13} /> : <ChevronRight size={13} />}
          Advanced
        </button>
        {advancedOpen && (
          <div className="px-3 pb-3 border-t border-nx-border">
            <div className="mt-3">
              <FieldLabel htmlFor="proj-id">Project ID (auto-generated)</FieldLabel>
              <input
                id="proj-id"
                type="text"
                value={state.projectId}
                readOnly
                className="w-full bg-nx-bg border border-nx-border rounded px-3 py-1.5 text-2xs text-nx-muted font-mono outline-none cursor-default"
              />
            </div>
          </div>
        )}
      </div>
    </div>
  )
}
