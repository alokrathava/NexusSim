import { useState, useCallback } from 'react'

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

const MOCK_CHANGES: GitFileChange[] = [
  { path: 'apps/desktop/src/features/firmware/FirmwareEditor.tsx',               status: 'M', staged: false },
  { path: 'apps/desktop/src/features/runtime-simulation/RuntimeSimulationEditor.tsx', status: 'M', staged: false },
  { path: 'apps/desktop/src/features/problems/ProblemsPanel.tsx',                status: 'A', staged: false },
  { path: 'packages/component-registry/sensors/hcsr04.json',                     status: 'M', staged: true },
  { path: 'packages/schema/src/project.schema.json',                             status: 'M', staged: true },
]

const MOCK_LOG: GitCommit[] = [
  { hash: 'b9c0b80', message: 'Add component library and project panels',           author: 'Alok Rathava', date: '2026-05-18' },
  { hash: 'c4c7d7c', message: 'Add new project wizard, daemon bridge & welcome UI', author: 'Alok Rathava', date: '2026-05-15' },
  { hash: '05026f0', message: 'Add desktop app, graphify outputs, and docs',         author: 'Alok Rathava', date: '2026-05-10' },
  { hash: '7f04f1f', message: 'Add daemon CI, JSON CLI output, and E2E tests',       author: 'Alok Rathava', date: '2026-05-05' },
]

const MOCK_BRANCHES = ['master', 'feat/network-engine', 'feat/thermal-engine', 'fix/electrical-rules']

export function useGit() {
  const [changes, setChanges] = useState<GitFileChange[]>(MOCK_CHANGES)
  const [log] = useState<GitCommit[]>(MOCK_LOG)
  const [branches] = useState<string[]>(MOCK_BRANCHES)
  const [commitMessage, setCommitMessage] = useState('')
  const [branch, setBranch] = useState('master')
  const [commitStatus, setCommitStatus] = useState<CommitStatus>('idle')
  const [ciStatus] = useState<CiStatus>('unknown')

  function toggleStaged(path: string) {
    setChanges((prev) =>
      prev.map((f) => (f.path === path ? { ...f, staged: !f.staged } : f)),
    )
  }

  function stageAll() {
    setChanges((prev) => prev.map((f) => ({ ...f, staged: true })))
  }

  function unstageAll() {
    setChanges((prev) => prev.map((f) => ({ ...f, staged: false })))
  }

  const commit = useCallback(async () => {
    if (!commitMessage.trim()) return
    const staged = changes.filter((f) => f.staged)
    if (staged.length === 0) return

    setCommitStatus('committing')
    await new Promise<void>((r) => setTimeout(r, 900))
    setCommitStatus('done')
    setChanges((prev) => prev.filter((f) => !f.staged))
    setCommitMessage('')
    setTimeout(() => setCommitStatus('idle'), 2500)
  }, [commitMessage, changes])

  const stagedCount   = changes.filter((f) => f.staged).length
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
    ciStatus,
    stagedCount,
    unstagedCount,
    toggleStaged,
    stageAll,
    unstageAll,
    commit,
  }
}
