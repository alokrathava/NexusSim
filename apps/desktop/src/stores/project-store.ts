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

const MOCK_RECENT: RecentProject[] = [
  {
    id: 'proj-1',
    name: 'Smart Robot Car',
    path: 'D:/Projects/NexusSim/SmartRobotCar',
    lastOpened: new Date(Date.now() - 1000 * 60 * 35).toISOString(),
    warningCount: 2,
    errorCount: 0,
    engineStatus: 'ready',
  },
  {
    id: 'proj-2',
    name: 'ESP32 Distance Gate',
    path: 'D:/Projects/NexusSim/ESP32DistanceGate',
    lastOpened: new Date(Date.now() - 1000 * 60 * 60 * 26).toISOString(),
    warningCount: 1,
    errorCount: 1,
    engineStatus: 'degraded',
  },
  {
    id: 'proj-3',
    name: 'Raspberry Pi Robot',
    path: 'D:/Projects/NexusSim/RPiRobot',
    lastOpened: new Date(Date.now() - 1000 * 60 * 60 * 72).toISOString(),
    warningCount: 0,
    errorCount: 0,
    engineStatus: 'ready',
  },
  {
    id: 'proj-4',
    name: 'Hexapod Walker',
    path: 'D:/Projects/NexusSim/HexapodWalker',
    lastOpened: new Date(Date.now() - 1000 * 60 * 60 * 24 * 8).toISOString(),
    warningCount: 4,
    errorCount: 2,
    engineStatus: 'degraded',
  },
]

export const useProjectStore = create<ProjectState>((set) => ({
  activeProjectPath: null,
  activeProjectName: null,
  recentProjects: MOCK_RECENT,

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
