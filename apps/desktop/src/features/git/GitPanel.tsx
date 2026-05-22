import {
  GitBranch, Plus, Minus, RotateCcw, GitCommit as GitCommitIcon,
  ArrowUp, ArrowDown, CheckCircle2, Loader2, Circle, AlertTriangle,
} from 'lucide-react'
import { clsx } from 'clsx'
import { useGit } from './useGit'
import type { GitFileStatus, CiStatus } from './useGit'

const STATUS_COLOR: Record<GitFileStatus, string> = {
  M: 'text-nx-warning',
  A: 'text-nx-success',
  D: 'text-nx-error',
  R: 'text-nx-info',
  '?': 'text-nx-muted',
}

const CI_CONFIG: Record<CiStatus, { label: string; color: string }> = {
  passing: { label: 'CI passing',  color: 'text-nx-success' },
  failing: { label: 'CI failing',  color: 'text-nx-error'   },
  running: { label: 'CI running',  color: 'text-nx-warning'  },
  unknown: { label: 'CI unknown',  color: 'text-nx-muted'    },
}

export function GitPanel() {
  const {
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
    loading,
    error,
  } = useGit()

  const ci = CI_CONFIG[ciStatus]

  if (error) {
    return (
      <div className="flex-1 flex items-center justify-center p-6">
        <div className="flex flex-col items-center gap-2 text-center max-w-xs">
          <AlertTriangle size={20} className="text-nx-warning" />
          <p className="text-xs text-nx-text-2">{error}</p>
        </div>
      </div>
    )
  }

  if (loading) {
    return (
      <div className="flex-1 flex items-center justify-center">
        <Loader2 size={16} className="animate-spin text-nx-muted" />
      </div>
    )
  }

  return (
    <div className="flex-1 flex overflow-hidden">

      {/* ── Left: staged / unstaged ────────────────────────────────────── */}
      <div className="w-[260px] shrink-0 flex flex-col border-r border-nx-border overflow-hidden">

        {/* Branch selector */}
        <div className="flex items-center gap-2 px-3 h-9 border-b border-nx-border shrink-0">
          <GitBranch size={11} className="text-nx-blue shrink-0" />
          <select
            value={branch}
            onChange={(e) => setBranch(e.target.value)}
            className="flex-1 bg-transparent text-xs text-nx-text-2 outline-none cursor-pointer"
          >
            {branches.map((b) => (
              <option key={b} value={b}>{b}</option>
            ))}
          </select>
          <span className={clsx('text-[10px] font-medium ml-auto shrink-0', ci.color)}>
            {ci.label}
          </span>
        </div>

        {/* Staged files */}
        <div className="border-b border-nx-border shrink-0">
          <div className="flex items-center gap-1 px-3 py-1 text-[10px] text-nx-muted uppercase tracking-wider">
            <span className="flex-1">Staged ({stagedCount})</span>
            <button
              onClick={unstageAll}
              title="Unstage all"
              className="hover:text-nx-text-2 transition-colors"
            >
              <Minus size={10} />
            </button>
          </div>
          {changes.filter((f) => f.staged).map((f) => (
            <div
              key={f.path}
              className="flex items-center gap-2 px-3 h-6 hover:bg-nx-panel-hov cursor-pointer text-[11px] group"
              onClick={() => toggleStaged(f.path)}
            >
              <span className={clsx('font-bold shrink-0 w-3', STATUS_COLOR[f.status])}>
                {f.status}
              </span>
              <span className="truncate text-nx-text-2 flex-1" title={f.path}>
                {f.path.split('/').pop()}
              </span>
              <Minus size={10} className="text-nx-muted opacity-0 group-hover:opacity-100 shrink-0" />
            </div>
          ))}
        </div>

        {/* Unstaged files */}
        <div className="flex-1 overflow-y-auto">
          <div className="flex items-center gap-1 px-3 py-1 text-[10px] text-nx-muted uppercase tracking-wider sticky top-0 bg-nx-panel">
            <span className="flex-1">Changes ({unstagedCount})</span>
            <button
              onClick={stageAll}
              title="Stage all"
              className="hover:text-nx-text-2 transition-colors"
            >
              <Plus size={10} />
            </button>
          </div>
          {changes.filter((f) => !f.staged).map((f) => (
            <div
              key={f.path}
              className="flex items-center gap-2 px-3 h-6 hover:bg-nx-panel-hov cursor-pointer text-[11px] group"
              onClick={() => toggleStaged(f.path)}
            >
              <span className={clsx('font-bold shrink-0 w-3', STATUS_COLOR[f.status])}>
                {f.status}
              </span>
              <span className="truncate text-nx-text-2 flex-1" title={f.path}>
                {f.path.split('/').pop()}
              </span>
              <Plus size={10} className="text-nx-muted opacity-0 group-hover:opacity-100 shrink-0" />
            </div>
          ))}
          {unstagedCount === 0 && (
            <p className="px-3 py-2 text-[11px] text-nx-muted">No unstaged changes.</p>
          )}
        </div>
      </div>

      {/* ── Right: commit + log ────────────────────────────────────────── */}
      <div className="flex-1 flex flex-col overflow-hidden">

        {/* Commit area */}
        <div className="border-b border-nx-border shrink-0 p-3 space-y-2">
          <textarea
            value={commitMessage}
            onChange={(e) => setCommitMessage(e.target.value)}
            placeholder="Commit message (required)"
            rows={2}
            className="w-full bg-nx-bg-2 border border-nx-border rounded px-2 py-1.5 text-xs text-nx-text placeholder:text-nx-muted outline-none focus:border-nx-blue resize-none"
          />

          <div className="flex items-center gap-2">
            <button
              onClick={() => void commit()}
              disabled={!commitMessage.trim() || stagedCount === 0 || commitStatus === 'committing'}
              className={clsx(
                'flex items-center gap-1.5 px-3 h-7 rounded text-xs font-medium transition-colors',
                !commitMessage.trim() || stagedCount === 0 || commitStatus === 'committing'
                  ? 'bg-nx-border text-nx-muted cursor-not-allowed'
                  : 'bg-nx-blue text-nx-bg hover:bg-sky-400',
              )}
            >
              {commitStatus === 'committing'
                ? <><Loader2 size={11} className="animate-spin" /> Committing…</>
                : <><GitCommitIcon size={11} /> Commit {stagedCount > 0 ? `(${stagedCount})` : ''}</>}
            </button>

            {commitStatus === 'done' && (
              <span className="flex items-center gap-1 text-xs text-nx-success">
                <CheckCircle2 size={11} /> Committed
              </span>
            )}

            <div className="flex-1" />

            <button className="flex items-center gap-1 px-2 h-7 rounded border border-nx-border text-xs text-nx-muted hover:text-nx-text-2 hover:bg-nx-panel-hov transition-colors">
              <ArrowDown size={11} /> Pull
            </button>
            <button className="flex items-center gap-1 px-2 h-7 rounded border border-nx-border text-xs text-nx-muted hover:text-nx-text-2 hover:bg-nx-panel-hov transition-colors">
              <ArrowUp size={11} /> Push
            </button>
          </div>
        </div>

        {/* Recent log */}
        <div className="flex-1 overflow-y-auto">
          <p className="px-3 py-1.5 text-[10px] text-nx-muted uppercase tracking-wider border-b border-nx-border/50">
            Recent commits
          </p>
          {log.map((c) => (
            <div
              key={c.hash}
              className="flex items-start gap-2 px-3 py-1.5 border-b border-nx-border/30 hover:bg-nx-panel-hov text-[11px] cursor-pointer"
            >
              <Circle size={8} className="text-nx-blue mt-1 shrink-0" />
              <div className="flex-1 min-w-0">
                <p className="text-nx-text-2 leading-snug truncate">{c.message}</p>
                <p className="text-nx-muted text-[10px]">{c.author} · {c.date}</p>
              </div>
              <span className="font-mono text-[10px] text-nx-muted shrink-0">{c.hash}</span>
            </div>
          ))}
        </div>

        {/* GitHub Actions placeholder */}
        <div className="border-t border-nx-border px-3 py-1.5 flex items-center gap-2 shrink-0 text-[11px] text-nx-muted">
          <RotateCcw size={10} className="text-nx-muted" />
          <span>GitHub Actions: Connect a GitHub remote to view CI runs.</span>
        </div>
      </div>
    </div>
  )
}
