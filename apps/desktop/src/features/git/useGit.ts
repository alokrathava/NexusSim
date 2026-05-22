import { useState, useCallback, useEffect } from 'react'
import { useProjectStore } from '../../stores/project-store'
import {
  gitStatus,
  gitLog,
  gitStage,
  gitUnstage,
  gitStageAll,
  gitUnstageAll,
  gitCommit,
  isTauriAvailable,
} from '../../services/tauriNative'

export type GitFileStatus = 'M' | 'A' | 'D' | 'R' | '?'
export type CommitStatus = 'idle' | 'committing' | 'done' | 'error'
export type CiStatus = 'passing' | 'failing' | 'running' | 'unknown'

export interface GitFileChange {
  path: string
  status: GitFileStatus
  staged: boolean
}

export interface GitCommit {
  hash: string
  message: string
  author: string
  date: string
}

function toFileStatus(s: string): GitFileStatus {
  if (s === 'A' || s === 'D' || s === 'R' || s === '?') return s
  return 'M'
}

export function useGit() {
  const projectPath = useProjectStore((s) => s.activeProjectPath)

  const [changes, setChanges] = useState<GitFileChange[]>([])
  const [log, setLog] = useState<GitCommit[]>([])
  const [branch, setBranchDisplay] = useState('HEAD')
  const [branches, setBranches] = useState<string[]>(['HEAD'])
  const [commitMessage, setCommitMessage] = useState('')
  const [commitStatus, setCommitStatus] = useState<CommitStatus>('idle')
  const [loading, setLoading] = useState(false)
  const [error, setError] = useState<string | null>(null)

  const refresh = useCallback(async () => {
    if (!projectPath) {
      setChanges([])
      setLog([])
      setBranchDisplay('HEAD')
      setBranches(['HEAD'])
      setError(null)
      return
    }

    setLoading(true)
    setError(null)

    const [statusResult, logResult] = await Promise.all([
      gitStatus(projectPath),
      gitLog(projectPath),
    ])

    setLoading(false)

    if (statusResult) {
      setChanges(
        statusResult.changes.map((f) => ({
          path: f.path,
          status: toFileStatus(f.status),
          staged: f.staged,
        })),
      )
      setBranchDisplay(statusResult.branch)
      if (statusResult.branches.length > 0) {
        setBranches(statusResult.branches)
      }
    } else {
      setChanges([])
      setError(
        isTauriAvailable()
          ? 'Not a git repository, or git is not installed.'
          : 'Git integration requires the desktop app.',
      )
    }

    if (logResult) {
      setLog(logResult)
    }
  }, [projectPath])

  useEffect(() => {
    void refresh()
  }, [refresh])

  const toggleStaged = useCallback(
    async (path: string) => {
      if (!projectPath) return
      const file = changes.find((f) => f.path === path)
      if (!file) return
      if (file.staged) {
        await gitUnstage(projectPath, path)
      } else {
        await gitStage(projectPath, path)
      }
      await refresh()
    },
    [projectPath, changes, refresh],
  )

  const stageAll = useCallback(async () => {
    if (!projectPath) return
    await gitStageAll(projectPath)
    await refresh()
  }, [projectPath, refresh])

  const unstageAll = useCallback(async () => {
    if (!projectPath) return
    await gitUnstageAll(projectPath)
    await refresh()
  }, [projectPath, refresh])

  const commit = useCallback(async () => {
    if (!projectPath || !commitMessage.trim()) return
    const staged = changes.filter((f) => f.staged)
    if (staged.length === 0) return

    setCommitStatus('committing')
    const result = await gitCommit(projectPath, commitMessage)
    if (result.ok) {
      setCommitStatus('done')
      setCommitMessage('')
      await refresh()
      setTimeout(() => setCommitStatus('idle'), 2500)
    } else {
      setCommitStatus('error')
      setTimeout(() => setCommitStatus('idle'), 3000)
    }
  }, [projectPath, commitMessage, changes, refresh])

  // Branch switching requires git checkout + conflict handling; display-only for now.
  const setBranch = useCallback((_branch: string) => {
    setBranchDisplay(_branch)
  }, [])

  const stagedCount = changes.filter((f) => f.staged).length
  const unstagedCount = changes.filter((f) => !f.staged).length

  return {
    changes,
    log,
    branches,
    commitMessage,
    setCommitMessage,
    branch,
    setBranch,
    commitStatus,
    ciStatus: 'unknown' as CiStatus,
    stagedCount,
    unstagedCount,
    toggleStaged,
    stageAll,
    unstageAll,
    commit,
    loading,
    error,
    refresh,
  }
}
