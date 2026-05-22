import React, { useEffect, useState } from 'react'
import {
  Code2, Hammer, Loader2, AlertCircle, AlertTriangle, Info,
  CheckCircle2, XCircle, X, FileCode, Trash2,
} from 'lucide-react'
import { clsx } from 'clsx'
import { useFirmware, tokenizeCppLine, tokenizeIniLine } from './useFirmware'
import type { Token, TokType, InlineDiagnostic, FileLang } from './useFirmware'
import { useProjectStore } from '@/stores/project-store'

// ── Token color map ────────────────────────────────────────────────────────

const TOKEN_CLASS: Record<TokType, string> = {
  preprocessor: 'text-purple-400',
  comment:      'text-nx-muted italic',
  string:       'text-nx-success',
  keyword:      'text-nx-blue font-semibold',
  builtin:      'text-nx-info',
  number:       'text-nx-warning',
  plain:        'text-nx-text',
}

// ── CodeLine component ─────────────────────────────────────────────────────

function CodeLine({ line, lang }: { line: string; lang: FileLang }) {
  const tokens: Token[] = lang === 'ini'
    ? tokenizeIniLine(line)
    : tokenizeCppLine(line)

  if (tokens.length === 0) return <span>&nbsp;</span>

  return (
    <>
      {tokens.map((tok, i) => (
        <span key={i} className={TOKEN_CLASS[tok.type]}>
          {tok.text}
        </span>
      ))}
    </>
  )
}

// ── Severity icon ──────────────────────────────────────────────────────────

function SevIcon({ sev }: { sev: InlineDiagnostic['severity'] }) {
  if (sev === 'error')   return <AlertCircle   size={12} className="text-nx-error shrink-0 mt-0.5" />
  if (sev === 'warning') return <AlertTriangle size={12} className="text-nx-warning shrink-0 mt-0.5" />
  return <Info size={12} className="text-nx-info shrink-0 mt-0.5" />
}

// ── Main editor ────────────────────────────────────────────────────────────

export function FirmwareEditor() {
  const activeProjectPath = useProjectStore((s) => s.activeProjectPath)
  const {
    targets, selectedTargetId, setSelectedTargetId,
    buildStatus, buildOutput, buildDiagnostics, inlineDiagnostics,
    files, activeFile, setActiveFile,
    loading, firmwareAvailable, runBuild,
  } = useFirmware(activeProjectPath ?? '')

  const [buildOpen, setBuildOpen] = useState(false)
  const [activeDiagLine, setActiveDiagLine] = useState<number | null>(null)

  const currentFile = files.find((f) => f.name === activeFile) ?? files[0]
  const lines = (currentFile?.content ?? '').split('\n')

  const diagByLine = new Map<number, InlineDiagnostic>()
  for (const d of inlineDiagnostics) diagByLine.set(d.line, d)

  const errCount  = inlineDiagnostics.filter((d) => d.severity === 'error').length
  const warnCount = inlineDiagnostics.filter((d) => d.severity === 'warning').length
  const infoCount = inlineDiagnostics.filter((d) => d.severity === 'info').length

  // Auto-open build panel when a build runs
  useEffect(() => {
    if (buildStatus !== 'idle') setBuildOpen(true)
  }, [buildStatus])

  if (loading) {
    return (
      <div className="flex-1 flex items-center justify-center bg-nx-bg text-nx-muted gap-2">
        <Loader2 size={14} className="animate-spin" />
        <span className="text-xs">Loading firmware files…</span>
      </div>
    )
  }

  if (!firmwareAvailable || files.length === 0) {
    return (
      <div className="flex-1 flex flex-col items-center justify-center bg-nx-bg text-nx-muted gap-3">
        <Code2 size={28} className="text-nx-border" />
        <div className="text-center">
          <p className="text-sm font-medium">No firmware files found</p>
          <p className="text-xs mt-1 text-nx-muted max-w-xs">
            Add firmware source files to the <span className="font-mono">firmware/</span> directory in your project, or create a <span className="font-mono">platformio.ini</span> at the project root.
          </p>
        </div>
      </div>
    )
  }

  return (
    <div className="flex-1 flex flex-col min-h-0 bg-nx-bg">

      {/* ── Toolbar ──────────────────────────────────────────────────────── */}
      <div className="flex items-center gap-2 px-3 h-10 border-b border-nx-border shrink-0 bg-nx-panel">
        <Code2 size={13} className="text-nx-blue" />
        <span className="text-xs font-semibold text-nx-text-2">Firmware</span>

        <div className="w-px h-4 bg-nx-border mx-1" />

        {!loading && targets.length > 0 && (
          <select
            value={selectedTargetId ?? ''}
            onChange={(e) => setSelectedTargetId(e.target.value)}
            className="h-7 px-2 rounded border border-nx-border bg-nx-bg-2 text-nx-text-2 text-xs focus:outline-none focus:border-nx-blue"
          >
            {targets.map((t) => (
              <option key={t.targetId} value={t.targetId}>
                {t.board} ({t.framework})
              </option>
            ))}
          </select>
        )}

        <button
          onClick={runBuild}
          disabled={buildStatus === 'building' || !selectedTargetId}
          className={clsx(
            'flex items-center gap-1.5 px-3 h-7 rounded text-xs font-medium transition-colors',
            buildStatus === 'building' || !selectedTargetId
              ? 'bg-nx-border text-nx-muted cursor-not-allowed'
              : 'bg-nx-blue text-nx-bg hover:bg-sky-400',
          )}
        >
          {buildStatus === 'building'
            ? <><Loader2 size={11} className="animate-spin" /> Building…</>
            : <><Hammer size={11} /> Build</>}
        </button>

        <button className="flex items-center gap-1 px-2 h-7 rounded text-xs text-nx-muted hover:text-nx-text-2 hover:bg-nx-panel-hov border border-nx-border transition-colors">
          <Trash2 size={11} /> Clean
        </button>

        <div className="flex-1" />

        {buildStatus === 'success' && (
          <span className="flex items-center gap-1 text-xs text-nx-success">
            <CheckCircle2 size={11} /> Build succeeded
          </span>
        )}
        {buildStatus === 'failed' && (
          <span className="flex items-center gap-1 text-xs text-nx-error">
            <XCircle size={11} /> Build failed
          </span>
        )}

        <div className="flex items-center gap-3 text-[11px]">
          {errCount  > 0 && <span className="flex items-center gap-1 text-nx-error"><AlertCircle size={10} /> {errCount}</span>}
          {warnCount > 0 && <span className="flex items-center gap-1 text-nx-warning"><AlertTriangle size={10} /> {warnCount}</span>}
          {infoCount > 0 && <span className="flex items-center gap-1 text-nx-info"><Info size={10} /> {infoCount}</span>}
        </div>
      </div>

      {/* ── File tabs ────────────────────────────────────────────────────── */}
      <div className="flex items-end bg-nx-bg-2 border-b border-nx-border shrink-0 overflow-x-auto">
        {files.map((f) => {
          const isActive = f.name === activeFile
          return (
            <button
              key={f.name}
              onClick={() => setActiveFile(f.name)}
              className={clsx(
                'flex items-center gap-1.5 px-3 h-7 shrink-0 border-r border-nx-border text-xs transition-colors select-none',
                isActive
                  ? 'bg-nx-panel text-nx-text border-t-2 border-t-nx-blue'
                  : 'text-nx-muted hover:text-nx-text-2 hover:bg-nx-panel-hov',
              )}
            >
              <FileCode size={11} />
              {f.name.split('/').pop()}
            </button>
          )
        })}
      </div>

      {/* ── Code editor area ─────────────────────────────────────────────── */}
      <div className="flex-1 overflow-auto font-mono text-xs bg-nx-bg leading-5">
        <table className="w-full border-collapse">
          <tbody>
            {lines.map((line, idx) => {
              const lineNum = idx + 1
              const diag = diagByLine.get(lineNum)
              const isExpanded = activeDiagLine === lineNum

              return (
                <React.Fragment key={lineNum}>
                  <tr
                    onClick={() => diag && setActiveDiagLine(isExpanded ? null : lineNum)}
                    className={clsx(
                      'group',
                      diag ? 'cursor-pointer' : '',
                      !isExpanded && 'hover:bg-nx-panel-hov',
                      diag?.severity === 'error'   && 'bg-nx-error/[0.04]',
                      diag?.severity === 'warning' && 'bg-nx-warning/[0.04]',
                      diag?.severity === 'info'    && 'bg-nx-info/[0.04]',
                    )}
                  >
                    {/* Line number */}
                    <td className="select-none text-right pr-3 pl-4 w-12 text-nx-muted align-top pt-0.5 border-r border-nx-border/30 shrink-0">
                      {lineNum}
                    </td>

                    {/* Diagnostic gutter */}
                    <td className="w-5 text-center align-top pt-[5px] px-1 shrink-0">
                      {diag && (
                        <span
                          className={clsx(
                            'inline-block w-1.5 h-1.5 rounded-full',
                            diag.severity === 'error'   ? 'bg-nx-error'   :
                            diag.severity === 'warning' ? 'bg-nx-warning' : 'bg-nx-info',
                          )}
                        />
                      )}
                    </td>

                    {/* Code content */}
                    <td className="pl-2 pr-6 whitespace-pre align-top">
                      {line === '' ? ' ' : <CodeLine line={line} lang={currentFile.lang} />}
                    </td>
                  </tr>

                  {/* Inline diagnostic expansion */}
                  {diag && isExpanded && (
                    <tr>
                      <td colSpan={3} className="py-1.5 px-4">
                        <div
                          className={clsx(
                            'ml-12 rounded border px-3 py-2 flex items-start gap-2 font-sans',
                            diag.severity === 'error'
                              ? 'border-nx-error bg-nx-error/10'
                              : diag.severity === 'warning'
                                ? 'border-nx-warning bg-nx-warning/10'
                                : 'border-nx-info bg-nx-info/10',
                          )}
                        >
                          <SevIcon sev={diag.severity} />
                          <div className="flex flex-col gap-0.5 min-w-0">
                            <p
                              className={clsx(
                                'text-xs font-medium',
                                diag.severity === 'error'   ? 'text-nx-error'   :
                                diag.severity === 'warning' ? 'text-nx-warning' : 'text-nx-info',
                              )}
                            >
                              {diag.message}
                            </p>
                            {diag.code && (
                              <p className="text-[10px] text-nx-muted font-mono">{diag.code}</p>
                            )}
                          </div>
                        </div>
                      </td>
                    </tr>
                  )}
                </React.Fragment>
              )
            })}
          </tbody>
        </table>
      </div>

      {/* ── Build output panel ───────────────────────────────────────────── */}
      {buildOpen && (
        <div className="h-[140px] shrink-0 flex flex-col border-t border-nx-border bg-nx-bg">
          <div className="flex items-center gap-2 px-3 py-1 bg-nx-bg-2 border-b border-nx-border shrink-0 text-[11px]">
            <Hammer size={11} className="text-nx-muted" />
            <span className="text-nx-muted font-medium">Build Output</span>
            <div className="flex-1" />
            <button
              onClick={() => setBuildOpen(false)}
              className="w-4 h-4 flex items-center justify-center rounded text-nx-muted hover:text-nx-text hover:bg-nx-panel-hov"
            >
              <X size={10} />
            </button>
          </div>

          <div className="flex-1 overflow-auto font-mono text-[11px] px-3 py-2 space-y-0.5">
            {buildStatus === 'building' && (
              <div className="flex items-center gap-1.5 text-nx-muted">
                <Loader2 size={10} className="animate-spin" /> Running build…
              </div>
            )}
            {buildOutput.split('\n').filter(Boolean).map((ln, i) => (
              <div
                key={i}
                className={clsx(
                  ln.includes('FAILED') || ln.toLowerCase().includes('error:')
                    ? 'text-nx-error'
                    : ln.includes('successful') || ln.includes('success')
                      ? 'text-nx-success'
                      : 'text-nx-text-2',
                )}
              >
                {ln}
              </div>
            ))}
            {buildDiagnostics.map((d, i) => (
              <div
                key={i}
                className={clsx(
                  d.severity === 'error'   ? 'text-nx-error'   :
                  d.severity === 'warning' ? 'text-nx-warning' : 'text-nx-info',
                )}
              >
                [{d.severity.toUpperCase()}] {d.code}: {d.message}
              </div>
            ))}
          </div>
        </div>
      )}

      {/* ── Status bar ───────────────────────────────────────────────────── */}
      <div className="flex items-center gap-4 px-3 h-6 border-t border-nx-border shrink-0 bg-nx-panel text-[10px]">
        <span className="text-nx-muted">
          {currentFile.name} · {lines.length} lines
        </span>
        <div className="flex-1" />
        <span className="text-nx-muted opacity-50">
          C++ / Arduino · Firmware from C++ FirmwareEngine
        </span>
      </div>
    </div>
  )
}
