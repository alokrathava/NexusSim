export type ActivityItem =
  | 'project'
  | 'components'
  | 'hardware'
  | 'firmware'
  | 'runtime'
  | 'network'
  | 'problems'
  | 'plugins'
  | 'mcp'
  | 'settings'

export type EditorTab =
  | 'hardware-topology'
  | 'wiring-diagram'
  | 'schematic'
  | 'physical-layout'
  | 'power-analysis'
  | 'firmware'
  | 'runtime-simulation'
  | 'network-topology'
  | 'diagnostics'

export type BottomTab =
  | 'problems'
  | 'build'
  | 'terminal'
  | 'runtime-events'
  | 'daemon-logs'
  | 'git'

export interface UIState {
  activeActivity: ActivityItem
  leftPanelOpen: boolean
  rightPanelOpen: boolean
  bottomPanelOpen: boolean
  activeEditorTab: EditorTab
  activeBottomTab: BottomTab
  openEditorTabs: EditorTab[]

  setActiveActivity: (item: ActivityItem) => void
  toggleLeftPanel: () => void
  toggleRightPanel: () => void
  toggleBottomPanel: () => void
  setActiveEditorTab: (tab: EditorTab) => void
  openEditorTab: (tab: EditorTab) => void
  closeEditorTab: (tab: EditorTab) => void
  setActiveBottomTab: (tab: BottomTab) => void
}
