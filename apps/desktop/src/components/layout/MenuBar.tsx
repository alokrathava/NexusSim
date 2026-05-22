import { clsx } from 'clsx'
import { useState, useCallback } from 'react'
import { useProjectStore } from '@/stores/project-store'
import { useUIStore } from '@/stores/ui-store'
import { openProject as daemonOpenProject } from '@/services/daemon/daemonCommands'
import { pickFolder } from '@/services/tauriNative'

interface MenuItem {
  label: string
  items: string[]
}

const MENUS: MenuItem[] = [
  { label: 'File',     items: ['New Project', 'Open Project…', 'Save', 'Save As…', '---', 'Close Project', '---', 'Exit'] },
  { label: 'Edit',     items: ['Undo', 'Redo', '---', 'Cut', 'Copy', 'Paste', '---', 'Find…', 'Replace…'] },
  { label: 'View',     items: ['Activity Bar', 'Left Panel', 'Right Panel', 'Bottom Panel', '---', 'Hardware Canvas', 'Physical Layout', 'Problems'] },
  { label: 'Navigate', items: ['Go to Component…', 'Go to File…', 'Next Problem', 'Previous Problem'] },
  { label: 'Run',      items: ['Start Simulation', 'Pause Simulation', 'Stop Simulation', 'Reset Simulation', '---', 'Validate Project', 'Run Build'] },
  { label: 'Tools',    items: ['Toolchain Health', 'Daemon Console', 'Component Registry', 'Plugin Manager', '---', 'Settings'] },
  { label: 'Git',      items: ['Commit…', 'Push', 'Pull', 'Branches…', 'Diff…'] },
  { label: 'Window',   items: ['Close Editor', 'Split Right', 'Split Down', '---', 'Reset Layout'] },
  { label: 'Help',     items: ['Documentation', 'Keyboard Shortcuts', 'Report Issue', '---', 'About NexusSim'] },
]

export function MenuBar() {
  const [open, setOpen] = useState<string | null>(null)
  const closeProject = useProjectStore((s) => s.closeProject)
  const storeOpenProject = useProjectStore((s) => s.openProject)
  const { setNewProjectWizardOpen } = useUIStore()

  const handleOpenProject = useCallback(async () => {
    const folderPath = await pickFolder()
    if (!folderPath) return
    const result = await daemonOpenProject(folderPath)
    if (result.success && result.data) {
      storeOpenProject(result.data.projectPath, result.data.project.name)
    }
  }, [storeOpenProject])

  const fileActions: Record<string, (() => void) | undefined> = {
    'New Project': () => setNewProjectWizardOpen(true),
    'Open Project…': () => { void handleOpenProject() },
    'Close Project': closeProject,
  }

  const handleItem = (menuLabel: string, item: string) => {
    setOpen(null)
    if (menuLabel === 'File') fileActions[item]?.()
  }

  return (
    <div
      className="flex items-center h-[28px] bg-nx-bg-2 border-b border-nx-border select-none shrink-0 px-1"
      onMouseLeave={() => setOpen(null)}
    >
      {MENUS.map((menu) => (
        <div key={menu.label} className="relative">
          <button
            className={clsx(
              'px-2.5 py-0.5 rounded text-xs text-nx-text-2 hover:text-nx-text hover:bg-nx-panel-hov transition-colors',
              open === menu.label && 'bg-nx-panel-hov text-nx-text',
            )}
            onMouseEnter={() => open && setOpen(menu.label)}
            onClick={() => setOpen(open === menu.label ? null : menu.label)}
          >
            {menu.label}
          </button>

          {open === menu.label && (
            <div className="absolute top-full left-0 mt-px z-50 min-w-[200px] bg-nx-bg-2 border border-nx-border rounded shadow-xl py-1">
              {menu.items.map((item, i) =>
                item === '---' ? (
                  <div key={i} className="my-1 border-t border-nx-border" />
                ) : (
                  <button
                    key={item}
                    className="w-full text-left px-4 py-1 text-xs text-nx-text-2 hover:text-nx-text hover:bg-nx-panel-hov transition-colors"
                    onClick={() => handleItem(menu.label, item)}
                  >
                    {item}
                  </button>
                ),
              )}
            </div>
          )}
        </div>
      ))}

      <div className="ml-auto flex items-center gap-3 pr-2 text-2xs text-nx-muted font-mono">
        NexusSim v0.1.0-dev
      </div>
    </div>
  )
}
