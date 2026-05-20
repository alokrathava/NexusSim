import { MenuBar } from '@/components/layout/MenuBar'
import { Toolbar } from '@/components/layout/Toolbar'
import { ActivityBar } from '@/components/layout/ActivityBar'
import { LeftPanel } from '@/components/layout/LeftPanel'
import { EditorArea } from '@/components/layout/EditorArea'
import { InspectorPanel } from '@/components/layout/InspectorPanel'
import { BottomPanel } from '@/components/layout/BottomPanel'
import { StatusBar } from '@/components/layout/StatusBar'
import { SettingsDialog } from '@/features/settings/SettingsDialog'
import { useUIStore } from '@/stores/ui-store'
import { useProjectStore } from '@/stores/project-store'
import { useDaemonStatus } from '@/hooks/useDaemonStatus'
import { useLiveValidation } from '@/hooks/useLiveValidation'

export function IDEShell() {
  const settingsOpen = useUIStore((s) => s.settingsOpen)
  const activeProjectPath = useProjectStore((s) => s.activeProjectPath)

  // Lifecycle hooks — mounted once at the shell level so the store stays
  // authoritative without each panel fetching its own health/summary.
  useDaemonStatus()
  useLiveValidation(activeProjectPath)

  return (
    <div className="flex flex-col h-screen w-screen overflow-hidden bg-nx-bg">
      <MenuBar />
      <Toolbar />

      <div className="flex flex-1 min-h-0 overflow-hidden">
        <ActivityBar />

        <div className="flex flex-1 min-w-0 overflow-hidden">
          <LeftPanel />

          <div className="flex flex-col flex-1 min-w-0 overflow-hidden">
            <div className="flex flex-1 min-h-0 overflow-hidden">
              <EditorArea />
              <InspectorPanel />
            </div>
            <BottomPanel />
          </div>
        </div>
      </div>

      <StatusBar />

      {settingsOpen && <SettingsDialog />}
    </div>
  )
}
