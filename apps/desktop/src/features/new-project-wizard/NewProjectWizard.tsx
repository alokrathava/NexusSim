import { useCallback, useEffect, useState } from 'react'
import { clsx } from 'clsx'
import { X, ChevronLeft, ChevronRight, CheckCircle2, Loader2 } from 'lucide-react'
import {
  BLANK_TEMPLATE_ID,
  makeDefaultWizardState,
  type WizardState,
  type WizardStep,
} from './wizardTypes'
import { validatePackageId } from './wizardUtils'
import { TEMPLATES } from './templates'
import { Step1SelectTemplate } from './steps/Step1SelectTemplate'
import { Step2ConfigureProject } from './steps/Step2ConfigureProject'
import { Step3ConfigureHardware } from './steps/Step3ConfigureHardware'
import { Step4ConfigureFirmware } from './steps/Step4ConfigureFirmware'
import { Step5ToolchainCheck } from './steps/Step5ToolchainCheck'
import { Step6Summary } from './steps/Step6Summary'
import { createProject } from '@/services/daemon/daemonCommands'
import { useProjectStore } from '@/stores/project-store'

const STEP_LABELS: Record<WizardStep, string> = {
  1: 'Select Template',
  2: 'Configure Project',
  3: 'Configure Hardware',
  4: 'Configure Firmware',
  5: 'Toolchain Check',
  6: 'Summary & Create',
}

const ALL_STEPS: WizardStep[] = [1, 2, 3, 4, 5, 6]

function getSequence(isBlank: boolean): WizardStep[] {
  return isBlank ? [1, 2, 6] : [1, 2, 3, 4, 5, 6]
}

function canAdvance(step: WizardStep, state: WizardState): boolean {
  if (step === 1) return state.selectedTemplate !== null
  if (step === 2) {
    return (
      state.projectName.trim().length > 0 &&
      validatePackageId(state.packageId) &&
      state.projectLocation.trim().length > 0
    )
  }
  return true
}

interface Props {
  onClose: () => void
}

export function NewProjectWizard({ onClose }: Props) {
  const openProject = useProjectStore((s) => s.openProject)

  const [state, setState] = useState<WizardState>(makeDefaultWizardState)
  const [currentStep, setCurrentStep] = useState<WizardStep>(1)
  const [creating, setCreating] = useState(false)
  const [createError, setCreateError] = useState<string | null>(null)

  const isBlank = state.selectedTemplate === BLANK_TEMPLATE_ID
  const sequence = getSequence(isBlank)
  const seqIdx = sequence.indexOf(currentStep)
  const isFirst = seqIdx === 0
  const isLast = seqIdx === sequence.length - 1

  useEffect(() => {
    function onKey(e: KeyboardEvent) {
      if (e.key === 'Escape') onClose()
    }
    window.addEventListener('keydown', onKey)
    return () => window.removeEventListener('keydown', onKey)
  }, [onClose])

  const handleUpdate = useCallback((patch: Partial<WizardState>) => {
    setState((s) => ({ ...s, ...patch }))
  }, [])

  const handleNext = useCallback(() => {
    if (!canAdvance(currentStep, state)) return
    const nextIdx = sequence.indexOf(currentStep) + 1
    if (nextIdx < sequence.length) setCurrentStep(sequence[nextIdx])
  }, [currentStep, sequence, state])

  const handleBack = useCallback(() => {
    const prevIdx = sequence.indexOf(currentStep) - 1
    if (prevIdx >= 0) setCurrentStep(sequence[prevIdx])
  }, [currentStep, sequence])

  const handleCreate = useCallback(async () => {
    if (creating) return
    setCreating(true)
    setCreateError(null)
    const result = await createProject(state.projectLocation, state.projectName.trim())
    if (result.success && result.data) {
      openProject(result.data.projectPath, state.projectName.trim())
      onClose()
    } else {
      setCreateError(result.errors[0]?.message ?? 'Failed to create project. Check daemon connection.')
      setCreating(false)
    }
  }, [creating, state, openProject, onClose])

  const template = TEMPLATES.find((t) => t.id === state.selectedTemplate) ?? null
  const nextDisabled = !canAdvance(currentStep, state)

  return (
    <div
      className="fixed inset-0 z-50 flex items-center justify-center bg-black/60 backdrop-blur-sm"
      onClick={(e) => { if (e.target === e.currentTarget) onClose() }}
    >
      <div className="flex flex-col w-[900px] h-[620px] bg-nx-bg-2 rounded-xl border border-nx-border shadow-2xl overflow-hidden">

        {/* Header */}
        <div className="flex items-center justify-between px-5 py-3.5 border-b border-nx-border bg-nx-bg shrink-0">
          <h1 className="text-sm font-semibold text-nx-text">New Project</h1>
          <button
            onClick={onClose}
            className="p-1 rounded text-nx-muted hover:text-nx-text hover:bg-nx-panel-hov transition-colors"
          >
            <X size={15} />
          </button>
        </div>

        <div className="flex flex-1 min-h-0">
          {/* Sidebar */}
          <div className="w-[200px] shrink-0 border-r border-nx-border bg-nx-bg flex flex-col py-4">
            {ALL_STEPS.map((step) => {
              const inSeq = sequence.includes(step)
              const isCurrent = step === currentStep
              const isDone = inSeq && sequence.indexOf(step) < seqIdx
              const isSkipped = !inSeq

              return (
                <div
                  key={step}
                  className={clsx(
                    'flex items-center gap-2.5 px-4 py-2.5 text-xs transition-colors',
                    isCurrent && 'text-nx-blue bg-nx-blue/5 border-r-2 border-nx-blue',
                    isDone && 'text-nx-success',
                    isSkipped && 'text-nx-muted/30',
                    !isCurrent && !isDone && !isSkipped && 'text-nx-muted',
                  )}
                >
                  {isDone ? (
                    <CheckCircle2 size={14} className="shrink-0" />
                  ) : (
                    <span className={clsx(
                      'w-[15px] h-[15px] rounded-full border flex items-center justify-center text-2xs shrink-0 font-medium',
                      isCurrent ? 'border-nx-blue text-nx-blue' : 'border-current',
                    )}>
                      {step}
                    </span>
                  )}
                  <span className={clsx('leading-tight', isSkipped && 'line-through')}>
                    {STEP_LABELS[step]}
                  </span>
                </div>
              )
            })}
          </div>

          {/* Content */}
          <div className="flex-1 flex flex-col min-w-0 overflow-hidden">
            <div className="flex-1 overflow-y-auto">
              {currentStep === 1 && (
                <Step1SelectTemplate state={state} onUpdate={handleUpdate} />
              )}
              {currentStep === 2 && (
                <Step2ConfigureProject state={state} onUpdate={handleUpdate} template={template} />
              )}
              {currentStep === 3 && (
                <Step3ConfigureHardware state={state} onUpdate={handleUpdate} template={template} />
              )}
              {currentStep === 4 && (
                <Step4ConfigureFirmware state={state} onUpdate={handleUpdate} />
              )}
              {currentStep === 5 && (
                <Step5ToolchainCheck state={state} />
              )}
              {currentStep === 6 && (
                <Step6Summary state={state} template={template} createError={createError} />
              )}
            </div>

            {/* Footer */}
            <div className="flex items-center justify-between px-5 py-3.5 border-t border-nx-border shrink-0 bg-nx-bg">
              <button
                onClick={onClose}
                className="text-xs text-nx-muted hover:text-nx-text transition-colors px-3 py-1.5 rounded hover:bg-nx-panel-hov"
              >
                Cancel
              </button>

              <div className="flex items-center gap-2">
                <button
                  onClick={handleBack}
                  disabled={isFirst}
                  className={clsx(
                    'flex items-center gap-1 text-xs px-3 py-1.5 rounded border transition-colors',
                    isFirst
                      ? 'border-nx-border/50 text-nx-muted/40 cursor-not-allowed'
                      : 'border-nx-border text-nx-text-2 hover:text-nx-text hover:bg-nx-panel-hov',
                  )}
                >
                  <ChevronLeft size={13} />
                  Back
                </button>

                {isLast ? (
                  <button
                    onClick={handleCreate}
                    disabled={creating}
                    className={clsx(
                      'flex items-center gap-1.5 text-xs px-4 py-1.5 rounded font-medium transition-opacity',
                      'bg-nx-blue text-white',
                      creating ? 'opacity-60 cursor-not-allowed' : 'hover:opacity-90',
                    )}
                  >
                    {creating && <Loader2 size={12} className="animate-spin" />}
                    {creating ? 'Creating…' : 'Create Project'}
                  </button>
                ) : (
                  <button
                    onClick={handleNext}
                    disabled={nextDisabled}
                    className={clsx(
                      'flex items-center gap-1 text-xs px-3 py-1.5 rounded font-medium transition-opacity',
                      'bg-nx-blue text-white',
                      nextDisabled ? 'opacity-40 cursor-not-allowed' : 'hover:opacity-90',
                    )}
                  >
                    Next
                    <ChevronRight size={13} />
                  </button>
                )}
              </div>
            </div>
          </div>
        </div>
      </div>
    </div>
  )
}
