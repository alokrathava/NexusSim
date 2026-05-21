import { clsx } from 'clsx'
import { CheckCircle2, XCircle, AlertTriangle, ExternalLink, Info } from 'lucide-react'
import type { WizardState } from '../wizardTypes'
import { openUrl } from '@/utils/openUrl'

type ToolStatus = 'detected' | 'missing' | 'not-needed'

interface ToolEntry {
  name: string
  status: ToolStatus
  detail?: string
  required: boolean
  installUrl?: string
}

function getToolchainEntries(state: WizardState): ToolEntry[] {
  const isPlatformIO = state.firmwareFramework === 'platformio'
  const isArduino    = state.firmwareFramework === 'arduino'
  const isCmake      = state.firmwareFramework === 'cmake'
  const isPython     = state.language === 'python' || state.language === 'micropython'

  return [
    {
      name: 'Git',
      status: 'detected',
      detail: '2.47.0 — C:/Program Files/Git/bin/git.exe',
      required: true,
    },
    {
      name: 'CMake',
      status: 'detected',
      detail: '3.31.4 — C:/msys64/ucrt64/bin/cmake.exe',
      required: isCmake,
    },
    {
      name: 'PlatformIO Core',
      status: isPlatformIO ? 'missing' : 'not-needed',
      detail: isPlatformIO ? 'Not found in PATH' : undefined,
      required: isPlatformIO,
      installUrl: 'https://platformio.org/install/cli',
    },
    {
      name: 'Arduino CLI',
      status: isArduino ? 'missing' : 'not-needed',
      detail: isArduino ? 'Not found in PATH' : undefined,
      required: isArduino,
      installUrl: 'https://arduino.github.io/arduino-cli',
    },
    {
      name: 'Python 3',
      status: 'detected',
      detail: '3.12.3 — C:/Python312/python.exe',
      required: isPython,
    },
    {
      name: 'ESP-IDF',
      status: state.firmwareFramework === 'espidf' ? 'missing' : 'not-needed',
      detail: state.firmwareFramework === 'espidf' ? 'Not found in PATH' : undefined,
      required: state.firmwareFramework === 'espidf',
    },
  ]
}

const STATUS_ICON: Record<ToolStatus, React.ReactNode> = {
  detected:   <CheckCircle2 size={13} className="text-nx-success shrink-0" />,
  missing:    <XCircle size={13} className="text-nx-error shrink-0" />,
  'not-needed': <span className="w-[13px] h-[13px] flex items-center justify-center shrink-0">
    <span className="w-2 h-2 rounded-full bg-nx-muted/30" />
  </span>,
}

const STATUS_LABEL: Record<ToolStatus, string> = {
  detected:     'Detected',
  missing:      'Missing',
  'not-needed': 'Not needed',
}

const STATUS_LABEL_CLASS: Record<ToolStatus, string> = {
  detected:     'text-nx-success',
  missing:      'text-nx-error',
  'not-needed': 'text-nx-muted',
}

interface Props {
  state: WizardState
}

export function Step5ToolchainCheck({ state }: Props) {
  const entries = getToolchainEntries(state)
  const requiredMissing = entries.filter((e) => e.required && e.status === 'missing')

  return (
    <div className="px-5 py-5">
      <div className="mb-5">
        <h2 className="text-sm font-semibold text-nx-text">Toolchain Check</h2>
        <p className="text-xs text-nx-muted mt-0.5">
          NexusSim checks for firmware build tools. Missing tools won&apos;t block project creation.
        </p>
      </div>

      <div className="border border-nx-border rounded-lg overflow-hidden mb-4">
        {/* Table header */}
        <div className="grid grid-cols-[1fr_auto_2fr_auto] gap-3 px-3 py-2 bg-nx-bg border-b border-nx-border">
          <span className="text-2xs font-semibold text-nx-muted uppercase tracking-wide">Tool</span>
          <span className="text-2xs font-semibold text-nx-muted uppercase tracking-wide">Status</span>
          <span className="text-2xs font-semibold text-nx-muted uppercase tracking-wide">Detail</span>
          <span className="text-2xs font-semibold text-nx-muted uppercase tracking-wide">Action</span>
        </div>

        {entries.map((entry) => (
          <div
            key={entry.name}
            className={clsx(
              'grid grid-cols-[1fr_auto_2fr_auto] gap-3 items-center px-3 py-2.5 border-b border-nx-border last:border-0',
              entry.status === 'not-needed' && 'opacity-50',
            )}
          >
            <div className="flex items-center gap-2">
              {STATUS_ICON[entry.status]}
              <span className={clsx(
                'text-xs',
                entry.required ? 'text-nx-text font-medium' : 'text-nx-text-2',
              )}>
                {entry.name}
                {entry.required && (
                  <span className="ml-1 text-2xs text-nx-blue">required</span>
                )}
              </span>
            </div>

            <span className={clsx('text-xs', STATUS_LABEL_CLASS[entry.status])}>
              {STATUS_LABEL[entry.status]}
            </span>

            <span className="text-2xs text-nx-muted font-mono truncate">
              {entry.detail ?? '—'}
            </span>

            <div className="flex items-center gap-1.5">
              {entry.status === 'missing' && entry.installUrl && (
                <button
                  className="flex items-center gap-1 text-2xs text-nx-blue hover:underline"
                  onClick={() => { void openUrl(entry.installUrl!) }}
                >
                  Install
                  <ExternalLink size={10} />
                </button>
              )}
              {entry.status === 'missing' && (
                <button className="text-2xs text-nx-muted hover:text-nx-text-2">
                  Set path
                </button>
              )}
            </div>
          </div>
        ))}
      </div>

      {requiredMissing.length > 0 ? (
        <div className="flex gap-2.5 p-3 rounded-lg border border-nx-warning/30 bg-nx-warning/5">
          <AlertTriangle size={14} className="text-nx-warning shrink-0 mt-0.5" />
          <div>
            <p className="text-xs font-medium text-nx-warning">
              {requiredMissing.map((e) => e.name).join(', ')} {requiredMissing.length === 1 ? 'is' : 'are'} missing
            </p>
            <p className="text-2xs text-nx-muted mt-0.5 leading-relaxed">
              You can still create the project and design hardware without these tools.
              Firmware builds will be unavailable until installed.
            </p>
          </div>
        </div>
      ) : (
        <div className="flex gap-2.5 p-3 rounded-lg border border-nx-success/20 bg-nx-success/5">
          <Info size={14} className="text-nx-success shrink-0 mt-0.5" />
          <p className="text-xs text-nx-success">
            All required toolchains detected. Firmware build is ready.
          </p>
        </div>
      )}
    </div>
  )
}
