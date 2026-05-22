import { useCallback, useEffect, useRef, useState } from 'react'
import * as cmds from '@/services/daemon/daemonCommands'
import { readProjectTree, readProjectFile } from '@/services/tauriNative'
import type { FsNode } from '@/services/tauriNative'
import type { FirmwareTarget, FirmwareDiagnostic } from '@/services/daemon/daemonTypes'

export type TokType = 'preprocessor' | 'comment' | 'string' | 'keyword' | 'builtin' | 'number' | 'plain'

export interface Token { type: TokType; text: string }

export interface InlineDiagnostic {
  line: number
  severity: 'error' | 'warning' | 'info'
  message: string
  code?: string
}

export type BuildStatus = 'idle' | 'building' | 'success' | 'failed'

export type FileLang = 'cpp' | 'ini' | 'text'

export interface FirmwareFile {
  name: string
  relativePath: string
  lang: FileLang
  content: string
}

export interface UseFirmwareResult {
  targets: FirmwareTarget[]
  selectedTargetId: string | null
  setSelectedTargetId: (id: string) => void
  buildStatus: BuildStatus
  buildOutput: string
  buildDiagnostics: FirmwareDiagnostic[]
  inlineDiagnostics: InlineDiagnostic[]
  files: FirmwareFile[]
  activeFile: string
  setActiveFile: (name: string) => void
  loading: boolean
  firmwareAvailable: boolean
  runBuild: () => void
}

// ── Language detection ──────────────────────────────────────────────────────

const FIRMWARE_EXTS: Record<string, FileLang> = {
  cpp: 'cpp', c: 'cpp', h: 'cpp', hpp: 'cpp', ino: 'cpp',
  ini: 'ini',
  py: 'text', s: 'text', txt: 'text',
}

function langFromName(name: string): FileLang {
  const ext = name.split('.').pop()?.toLowerCase() ?? ''
  return FIRMWARE_EXTS[ext] ?? 'text'
}

function isFirmwareFile(name: string): boolean {
  const ext = name.split('.').pop()?.toLowerCase() ?? ''
  return ext in FIRMWARE_EXTS || name.toLowerCase() === 'cmakelists.txt'
}

function collectFirmwarePaths(node: FsNode, paths: string[] = []): string[] {
  if (node.kind === 'file' && isFirmwareFile(node.name)) {
    paths.push(node.relativePath)
  }
  for (const child of node.children) {
    collectFirmwarePaths(child, paths)
  }
  return paths
}

// ── Hook ───────────────────────────────────────────────────────────────────

export function useFirmware(projectPath: string): UseFirmwareResult {
  const [targets, setTargets] = useState<FirmwareTarget[]>([])
  const [selectedTargetId, setSelectedTargetId] = useState<string | null>(null)
  const [buildStatus, setBuildStatus] = useState<BuildStatus>('idle')
  const [buildOutput, setBuildOutput] = useState('')
  const [buildDiagnostics, setBuildDiagnostics] = useState<FirmwareDiagnostic[]>([])
  const [files, setFiles] = useState<FirmwareFile[]>([])
  const [activeFile, setActiveFile] = useState('')
  const [loading, setLoading] = useState(true)
  const [firmwareAvailable, setFirmwareAvailable] = useState(false)
  const seqRef = useRef(0)

  useEffect(() => {
    if (!projectPath) {
      setLoading(false)
      setFirmwareAvailable(false)
      return
    }

    let cancelled = false
    const seq = ++seqRef.current

    void (async () => {
      setLoading(true)
      setFiles([])
      setFirmwareAvailable(false)

      const [targetsRes, treeResult] = await Promise.all([
        cmds.firmwareTargets(projectPath),
        readProjectTree(projectPath),
      ])

      if (cancelled || seq !== seqRef.current) return

      // Wire firmware targets from daemon
      if (targetsRes.success && targetsRes.data?.targets.length) {
        setTargets(targetsRes.data.targets)
        setSelectedTargetId(targetsRes.data.targets[0].targetId)
      } else {
        setTargets([])
      }

      // Enumerate real firmware files from project tree
      if (treeResult) {
        const firmwareDir = treeResult.children.find(
          (n) => n.kind === 'dir' && n.name.toLowerCase() === 'firmware',
        )
        const rootFirmwarePaths: string[] = []

        if (firmwareDir) {
          collectFirmwarePaths(firmwareDir, rootFirmwarePaths)
        }

        // Also pick up root-level config files (platformio.ini, CMakeLists.txt)
        for (const child of treeResult.children) {
          if (child.kind === 'file' && isFirmwareFile(child.name)) {
            rootFirmwarePaths.push(child.relativePath)
          }
        }

        if (rootFirmwarePaths.length > 0) {
          setFirmwareAvailable(true)
          // Load the first file eagerly; others load on demand
          const firstPath = rootFirmwarePaths[0]
          const firstContent = await readProjectFile(projectPath, firstPath)

          if (!cancelled && seq === seqRef.current) {
            const loadedFiles: FirmwareFile[] = rootFirmwarePaths.map((rp) => ({
              name: rp,
              relativePath: rp,
              lang: langFromName(rp),
              content: rp === firstPath ? (firstContent ?? '') : '',
            }))
            setFiles(loadedFiles)
            setActiveFile(firstPath)
          }
        } else {
          setFirmwareAvailable(false)
        }
      }

      if (!cancelled && seq === seqRef.current) {
        setLoading(false)
      }
    })()

    return () => { cancelled = true }
  }, [projectPath])

  // Load file content on demand when user switches active file
  const handleSetActiveFile = useCallback(async (name: string) => {
    setActiveFile(name)
    const existing = files.find((f) => f.name === name)
    if (existing?.content) return // already loaded

    const content = await readProjectFile(projectPath, name)
    setFiles((prev) =>
      prev.map((f) => f.name === name ? { ...f, content: content ?? '' } : f),
    )
  }, [files, projectPath])

  const runBuild = useCallback(() => {
    if (!selectedTargetId) return
    setBuildStatus('building')
    setBuildOutput('[nexussim] Starting build…\n')
    setBuildDiagnostics([])
    void (async () => {
      const res = await cmds.buildFirmware(projectPath, selectedTargetId)
      if (res.success && res.data) {
        const hasErrors = res.data.diagnostics.some((d) => d.severity === 'error')
        setBuildStatus(hasErrors ? 'failed' : 'success')
        const header = hasErrors
          ? '[nexussim] Build FAILED\n'
          : '[nexussim] Build successful.\n'
        setBuildOutput(header + (res.data.output ?? ''))
        setBuildDiagnostics(res.data.diagnostics)
      } else {
        setBuildStatus('failed')
        setBuildOutput('[nexussim] Build failed: ' + (res.errors[0]?.message ?? 'Unknown error'))
      }
    })()
  }, [projectPath, selectedTargetId])

  return {
    targets,
    selectedTargetId,
    setSelectedTargetId,
    buildStatus,
    buildOutput,
    buildDiagnostics,
    inlineDiagnostics: [],
    files,
    activeFile,
    setActiveFile: (name) => { void handleSetActiveFile(name) },
    loading,
    firmwareAvailable,
    runBuild,
  }
}

// ── Tokenizers ─────────────────────────────────────────────────────────────

const CPP_KEYWORD_SET = new Set([
  'void', 'int', 'bool', 'char', 'float', 'double', 'unsigned', 'long', 'short',
  'const', 'static', 'return', 'if', 'else', 'for', 'while', 'do', 'break',
  'continue', 'struct', 'class', 'true', 'false', 'nullptr', 'auto', 'inline',
  'new', 'delete', 'namespace', 'using', 'typedef', 'enum', 'public', 'private',
  'protected', 'template', 'typename', 'sizeof', 'switch', 'case', 'default',
])

const ARDUINO_BUILTIN_SET = new Set([
  'setup', 'loop', 'pinMode', 'digitalWrite', 'digitalRead', 'analogWrite',
  'analogRead', 'delay', 'delayMicroseconds', 'millis', 'micros',
  'HIGH', 'LOW', 'INPUT', 'OUTPUT', 'INPUT_PULLUP',
  'Serial', 'begin', 'println', 'print', 'write', 'read', 'available',
  'attach', 'detach', 'tone', 'noTone', 'attachInterrupt', 'detachInterrupt',
])

export function tokenizeCppLine(line: string): Token[] {
  if (/^\s*#/.test(line)) return [{ type: 'preprocessor', text: line }]

  const result: Token[] = []
  let i = 0

  while (i < line.length) {
    // Line comment
    if (line[i] === '/' && line[i + 1] === '/') {
      result.push({ type: 'comment', text: line.slice(i) })
      break
    }

    // Block comment start (simplified — single line only)
    if (line[i] === '/' && line[i + 1] === '*') {
      const end = line.indexOf('*/', i + 2)
      const text = end >= 0 ? line.slice(i, end + 2) : line.slice(i)
      result.push({ type: 'comment', text })
      i = end >= 0 ? end + 2 : line.length
      continue
    }

    // String literal
    if (line[i] === '"') {
      let j = i + 1
      while (j < line.length && !(line[j] === '"' && line[j - 1] !== '\\')) j++
      result.push({ type: 'string', text: line.slice(i, Math.min(j + 1, line.length)) })
      i = j + 1
      continue
    }

    // Char literal
    if (line[i] === "'") {
      let j = i + 1
      while (j < line.length && !(line[j] === "'" && line[j - 1] !== '\\')) j++
      result.push({ type: 'string', text: line.slice(i, Math.min(j + 1, line.length)) })
      i = j + 1
      continue
    }

    // Number (not preceded by word char)
    if (/\d/.test(line[i]) && (i === 0 || !/\w/.test(line[i - 1]))) {
      let j = i
      while (j < line.length && /[\d.xXa-fA-FuUlL]/.test(line[j])) j++
      result.push({ type: 'number', text: line.slice(i, j) })
      i = j
      continue
    }

    // Identifier → keyword / builtin / plain
    if (/[a-zA-Z_]/.test(line[i])) {
      let j = i
      while (j < line.length && /\w/.test(line[j])) j++
      const word = line.slice(i, j)
      const type: TokType = CPP_KEYWORD_SET.has(word)
        ? 'keyword'
        : ARDUINO_BUILTIN_SET.has(word)
          ? 'builtin'
          : 'plain'
      result.push({ type, text: word })
      i = j
      continue
    }

    // Accumulate non-special chars as plain
    let j = i
    while (
      j < line.length &&
      !/[a-zA-Z_\d"'\/]/.test(line[j]) &&
      !(line[j] === '/' && (line[j + 1] === '/' || line[j + 1] === '*'))
    ) j++
    if (j > i) {
      result.push({ type: 'plain', text: line.slice(i, j) })
      i = j
    } else {
      result.push({ type: 'plain', text: line[i] })
      i++
    }
  }

  return result
}

export function tokenizeIniLine(line: string): Token[] {
  if (/^\s*[;#]/.test(line)) return [{ type: 'comment', text: line }]
  if (/^\s*\[.*\]/.test(line)) return [{ type: 'keyword', text: line }]
  const eqIdx = line.indexOf('=')
  if (eqIdx >= 0) {
    return [
      { type: 'builtin', text: line.slice(0, eqIdx) },
      { type: 'plain', text: '=' },
      { type: 'string', text: line.slice(eqIdx + 1) },
    ]
  }
  return [{ type: 'plain', text: line }]
}
