import { clsx } from 'clsx'
import { FileText, Folder, AlertCircle, CheckCircle2 } from 'lucide-react'
import { computeProjectPath } from '../wizardUtils'
import { BLANK_TEMPLATE_ID } from '../wizardTypes'
import type { WizardState, TemplateDefinition } from '../wizardTypes'
import { TEMPLATES } from '../templates'

const FRAMEWORK_LABEL: Record<string, string> = {
  platformio: 'PlatformIO',
  arduino:    'Arduino',
  cmake:      'CMake',
  espidf:     'ESP-IDF',
  none:       'None',
}

const LANG_LABEL: Record<string, string> = {
  cpp:         'C / C++',
  python:      'Python',
  micropython: 'MicroPython',
}

function FileRow({ name, isDir }: { name: string; isDir?: boolean }) {
  return (
    <div className="flex items-center gap-2 py-0.5">
      {isDir
        ? <Folder size={12} className="text-nx-blue/70 shrink-0" />
        : <FileText size={12} className="text-nx-muted shrink-0" />}
      <span className="text-2xs font-mono text-nx-text-2">{name}</span>
    </div>
  )
}

function SummaryRow({ label, value }: { label: string; value: string }) {
  return (
    <div className="flex items-baseline gap-2">
      <span className="text-2xs text-nx-muted w-28 shrink-0">{label}</span>
      <span className="text-xs text-nx-text font-medium">{value || '—'}</span>
    </div>
  )
}

interface Props {
  state: WizardState
  template: TemplateDefinition | null
  createError: string | null
}

export function Step6Summary({ state, template, createError }: Props) {
  const projectPath = computeProjectPath(state.projectLocation, state.projectName)
  const isBlank = state.selectedTemplate === BLANK_TEMPLATE_ID
  const selectedTemplate = template ?? TEMPLATES.find((t) => t.id === state.selectedTemplate)
  const hasFirmware = state.firmwareOption !== 'skip' && state.createFirmwareFolder

  const firmwareFolderName = `firmware/${state.primaryBoard || 'main'}/`

  const filesToCreate = isBlank
    ? ['nexus.project.json']
    : [
        'nexus.project.json',
        'hardware/topology.json',
        'hardware/schematic.json',
        'physical/physical-layout.json',
        'simulation/runtime.json',
        'simulation/network.json',
        'simulation/diagnostics.json',
        'components/local-components.json',
        'plugins/enabled-plugins.json',
      ]

  return (
    <div className="px-5 py-5 space-y-5">
      <div>
        <h2 className="text-sm font-semibold text-nx-text">Summary</h2>
        <p className="text-xs text-nx-muted mt-0.5">Review your project setup before creating.</p>
      </div>

      {/* Project details */}
      <div className="border border-nx-border rounded-lg p-4 space-y-2.5">
        <p className="text-xs font-semibold text-nx-text-2 mb-1">Project Details</p>
        <SummaryRow label="Name"        value={state.projectName || '(unnamed)'} />
        <SummaryRow label="Package ID"  value={state.packageId} />
        <SummaryRow label="Location"    value={projectPath} />
        <SummaryRow label="Template"    value={selectedTemplate?.name ?? '—'} />
        <SummaryRow label="Board"       value={state.primaryBoard} />
        <SummaryRow label="Framework"   value={FRAMEWORK_LABEL[state.firmwareFramework] ?? state.firmwareFramework} />
        <SummaryRow label="Language"    value={LANG_LABEL[state.language] ?? state.language} />
        <SummaryRow label="Simulation"  value={state.simulationProfile} />
      </div>

      {/* Files to be created */}
      <div className="border border-nx-border rounded-lg p-4">
        <p className="text-xs font-semibold text-nx-text-2 mb-2.5">Files to Create</p>
        <div className="pl-1 space-y-0.5">
          {filesToCreate.map((f) => (
            <FileRow key={f} name={f} />
          ))}
          {hasFirmware && (
            <FileRow name={firmwareFolderName} isDir />
          )}
        </div>
        {!isBlank && (
          <p className="text-2xs text-nx-muted mt-3">
            Hardware and simulation files are initialized with empty defaults by the C++ Project Engine.
          </p>
        )}
      </div>

      {/* Hardware summary (non-blank) */}
      {!isBlank && (
        <div className="border border-nx-border rounded-lg p-4">
          <p className="text-xs font-semibold text-nx-text-2 mb-2.5">Hardware Components</p>
          {Object.entries(state.hardware).map(([key, val]) => {
            if (key === 'physicalPreset') {
              if (!val) return null
              return (
                <div key={key} className="flex gap-2 text-xs mb-1">
                  <span className="text-nx-muted w-20 shrink-0 capitalize">Layout</span>
                  <span className="text-nx-text">{val as string}</span>
                </div>
              )
            }
            const items = val as string[]
            if (!items.length) return null
            return (
              <div key={key} className="flex gap-2 text-xs mb-1">
                <span className="text-nx-muted w-20 shrink-0 capitalize">{key}</span>
                <span className="text-nx-text">{items.join(', ')}</span>
              </div>
            )
          })}
        </div>
      )}

      {/* Daemon limitation notice */}
      <div className={clsx(
        'flex gap-2.5 p-3 rounded-lg border text-2xs leading-relaxed',
        'border-nx-blue/20 bg-nx-blue/5 text-nx-muted',
      )}>
        <CheckCircle2 size={13} className="text-nx-blue shrink-0 mt-0.5" />
        <span>
          The project folder will be created by the C++ Project Engine via the daemon.
          Template configuration (hardware, firmware, simulation profile) will be applied in a future daemon update.
        </span>
      </div>

      {/* Create error */}
      {createError && (
        <div className="flex gap-2.5 p-3 rounded-lg border border-nx-error/30 bg-nx-error/5">
          <AlertCircle size={13} className="text-nx-error shrink-0 mt-0.5" />
          <div>
            <p className="text-xs font-medium text-nx-error">Failed to create project</p>
            <p className="text-2xs text-nx-muted mt-0.5">{createError}</p>
          </div>
        </div>
      )}
    </div>
  )
}
