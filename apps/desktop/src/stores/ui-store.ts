import { create } from 'zustand'
import type {
  UIState, ActivityItem, EditorTab, BottomTab,
  DaemonStatus, DiagnosticCounts, RuntimeStatus,
} from '@/types/ui'

export const useUIStore = create<UIState>((set) => ({
  // ── Layout ────────────────────────────────────────────────────────────────
  activeActivity: 'project',
  leftPanelOpen: true,
  rightPanelOpen: true,
  bottomPanelOpen: true,
  settingsOpen: false,
  newProjectWizardOpen: false,
  activeEditorTab: 'hardware-topology',
  activeBottomTab: 'problems',
  openEditorTabs: [],

  // ── Daemon / engine state ─────────────────────────────────────────────────
  daemonStatus: 'checking',
  engineCount: 0,
  engineTotal: 0,

  // ── Diagnostics ───────────────────────────────────────────────────────────
  diagnosticCounts: null,

  // ── Runtime ───────────────────────────────────────────────────────────────
  runtimeStatus: 'idle',

  // ── Layout actions ────────────────────────────────────────────────────────
  setActiveActivity: (item: ActivityItem) =>
    set((s) => ({
      activeActivity: item,
      leftPanelOpen: s.activeActivity === item ? !s.leftPanelOpen : true,
    })),

  toggleLeftPanel: () => set((s) => ({ leftPanelOpen: !s.leftPanelOpen })),
  toggleRightPanel: () => set((s) => ({ rightPanelOpen: !s.rightPanelOpen })),
  toggleBottomPanel: () => set((s) => ({ bottomPanelOpen: !s.bottomPanelOpen })),
  toggleSettings: () => set((s) => ({ settingsOpen: !s.settingsOpen })),
  setNewProjectWizardOpen: (open: boolean) => set({ newProjectWizardOpen: open }),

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

  // ── Daemon / engine actions ───────────────────────────────────────────────
  setDaemonStatus: (status: DaemonStatus, engineCount?: number, engineTotal?: number) =>
    set((s) => ({
      daemonStatus: status,
      engineCount: engineCount ?? s.engineCount,
      engineTotal: engineTotal ?? s.engineTotal,
    })),

  // ── Diagnostics actions ───────────────────────────────────────────────────
  setDiagnosticCounts: (counts: DiagnosticCounts | null) => set({ diagnosticCounts: counts }),

  // ── Runtime actions ───────────────────────────────────────────────────────
  setRuntimeStatus: (status: RuntimeStatus) => set({ runtimeStatus: status }),
}))
