import { create } from 'zustand'

export interface RecentProject {
  id: string
  name: string
  path: string
  lastOpened: string
  warningCount: number
  errorCount: number
  engineStatus: 'ready' | 'degraded' | 'unknown'
}

interface ProjectState {
  activeProjectPath: string | null
  activeProjectName: string | null
  recentProjects: RecentProject[]
  openProject: (path: string, name: string) => void
  closeProject: () => void
  addRecentProject: (project: Omit<RecentProject, 'id'>) => void
  removeRecentProject: (id: string) => void
  clearRecentProjects: () => void
}

export const useProjectStore = create<ProjectState>((set) => ({
  activeProjectPath: null,
  activeProjectName: null,
  recentProjects: [],

  openProject: (path, name) =>
    set((s) => {
      const now = new Date().toISOString()
      const exists = s.recentProjects.some((p) => p.path === path)
      const updated: RecentProject[] = exists
        ? s.recentProjects.map((p) =>
            p.path === path ? { ...p, lastOpened: now } : p,
          )
        : [
            {
              id: crypto.randomUUID(),
              name,
              path,
              lastOpened: now,
              warningCount: 0,
              errorCount: 0,
              engineStatus: 'unknown',
            },
            ...s.recentProjects,
          ]
      return { activeProjectPath: path, activeProjectName: name, recentProjects: updated }
    }),

  closeProject: () => set({ activeProjectPath: null, activeProjectName: null }),

  addRecentProject: (project) =>
    set((s) => ({
      recentProjects: [
        { ...project, id: crypto.randomUUID() },
        ...s.recentProjects.filter((p) => p.path !== project.path),
      ],
    })),

  removeRecentProject: (id) =>
    set((s) => ({ recentProjects: s.recentProjects.filter((p) => p.id !== id) })),

  clearRecentProjects: () => set({ recentProjects: [] }),
}))
