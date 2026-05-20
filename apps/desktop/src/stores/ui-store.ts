import { create } from 'zustand'
import type { UIState, ActivityItem, EditorTab, BottomTab } from '@/types/ui'

export const useUIStore = create<UIState>((set) => ({
  activeActivity: 'project',
  leftPanelOpen: true,
  rightPanelOpen: true,
  bottomPanelOpen: true,
  activeEditorTab: 'hardware-topology',
  activeBottomTab: 'problems',
  openEditorTabs: ['hardware-topology', 'physical-layout', 'diagnostics'],

  setActiveActivity: (item: ActivityItem) =>
    set((s) => ({
      activeActivity: item,
      leftPanelOpen: s.activeActivity === item ? !s.leftPanelOpen : true,
    })),

  toggleLeftPanel: () => set((s) => ({ leftPanelOpen: !s.leftPanelOpen })),
  toggleRightPanel: () => set((s) => ({ rightPanelOpen: !s.rightPanelOpen })),
  toggleBottomPanel: () => set((s) => ({ bottomPanelOpen: !s.bottomPanelOpen })),

  setActiveEditorTab: (tab: EditorTab) => set({ activeEditorTab: tab }),

  openEditorTab: (tab: EditorTab) =>
    set((s) => ({
      openEditorTabs: s.openEditorTabs.includes(tab)
        ? s.openEditorTabs
        : [...s.openEditorTabs, tab],
      activeEditorTab: tab,
    })),

  closeEditorTab: (tab: EditorTab) =>
    set((s) => {
      const remaining = s.openEditorTabs.filter((t) => t !== tab)
      const active =
        s.activeEditorTab === tab
          ? (remaining[remaining.length - 1] ?? 'hardware-topology')
          : s.activeEditorTab
      return { openEditorTabs: remaining, activeEditorTab: active }
    }),

  setActiveBottomTab: (tab: BottomTab) => set({ activeBottomTab: tab }),
}))
