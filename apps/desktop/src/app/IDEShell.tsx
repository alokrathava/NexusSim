import { MenuBar } from '@/components/layout/MenuBar'
import { Toolbar } from '@/components/layout/Toolbar'
import { ActivityBar } from '@/components/layout/ActivityBar'
import { LeftPanel } from '@/components/layout/LeftPanel'
import { EditorArea } from '@/components/layout/EditorArea'
import { InspectorPanel } from '@/components/layout/InspectorPanel'
import { BottomPanel } from '@/components/layout/BottomPanel'
import { StatusBar } from '@/components/layout/StatusBar'

export function IDEShell() {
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
    </div>
  )
}
