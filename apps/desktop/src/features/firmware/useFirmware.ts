import { useCallback, useEffect, useRef, useState } from 'react'
import * as cmds from '@/services/daemon/daemonCommands'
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
  runBuild: () => void
}

// ── Mock firmware files ────────────────────────────────────────────────────

const FIRMWARE_FILES: FirmwareFile[] = [
  {
    name: 'src/main.cpp',
    lang: 'cpp',
    content: `#include <Arduino.h>
#include <Servo.h>
#include <NewPing.h>

#define TRIG_PIN      5
#define ECHO_PIN     18
#define SERVO_PIN    13
#define LED_PIN       2
#define MAX_DIST_CM 200

Servo gate;
NewPing sonar(TRIG_PIN, ECHO_PIN, MAX_DIST_CM);

void setup() {
  Serial.begin(115200);
  gate.attach(SERVO_PIN);
  gate.write(0);
  pinMode(LED_PIN, OUTPUT);
  Serial.println("ESP32 Distance Gate ready.");
}

void loop() {
  unsigned int dist = sonar.ping_cm();
  Serial.print("Distance: ");
  Serial.print(dist);
  Serial.println(" cm");

  if (dist > 0 && dist < 30) {
    gate.write(90);
    digitalWrite(LED_PIN, HIGH);
  } else {
    gate.write(0);
    digitalWrite(LED_PIN, LOW);
  }

  delay(100);
}
`,
  },
  {
    name: 'platformio.ini',
    lang: 'ini',
    content: `[env:esp32dev]
platform  = espressif32
board     = esp32dev
framework = arduino

lib_deps =
  mikalhart/NewPing@^1.9.7
  madhephaestus/ESP32Servo@^0.13.0

monitor_speed = 115200
`,
  },
]

// Static inline diagnostics tied to the mock code above
const INLINE_DIAGS: InlineDiagnostic[] = [
  {
    line: 6,
    severity: 'warning',
    message: 'HC-SR04 ECHO outputs 5V but ESP32 GPIO 18 is 3.3V tolerant. Add a voltage divider or logic level shifter.',
    code: 'ELEC_VOLTAGE_MISMATCH',
  },
  {
    line: 16,
    severity: 'info',
    message: 'Servo powered from ESP32 3.3V rail. SG90 recommends 4.8–6V. Consider a dedicated 5V rail.',
    code: 'POWER_SERVO_RAIL',
  },
]

// ── Hook ───────────────────────────────────────────────────────────────────

export function useFirmware(projectPath: string): UseFirmwareResult {
  const [targets, setTargets] = useState<FirmwareTarget[]>([])
  const [selectedTargetId, setSelectedTargetId] = useState<string | null>(null)
  const [buildStatus, setBuildStatus] = useState<BuildStatus>('idle')
  const [buildOutput, setBuildOutput] = useState('')
  const [buildDiagnostics, setBuildDiagnostics] = useState<FirmwareDiagnostic[]>([])
  const [activeFile, setActiveFile] = useState(FIRMWARE_FILES[0].name)
  const [loading, setLoading] = useState(true)
  const seqRef = useRef(0)

  useEffect(() => {
    let cancelled = false
    const seq = ++seqRef.current
    void (async () => {
      setLoading(true)
      const res = await cmds.firmwareTargets(projectPath)
      if (cancelled || seq !== seqRef.current) return
      if (res.success && res.data?.targets.length) {
        setTargets(res.data.targets)
        setSelectedTargetId(res.data.targets[0].targetId)
      }
      setLoading(false)
    })()
    return () => { cancelled = true }
  }, [projectPath])

  const runBuild = useCallback(() => {
    if (!selectedTargetId) return
    setBuildStatus('building')
    setBuildOutput('[nexussim] Starting build…\n')
    setBuildDiagnostics([])
    void (async () => {
      await new Promise<void>((r) => setTimeout(r, 1200))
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
    inlineDiagnostics: INLINE_DIAGS,
    files: FIRMWARE_FILES,
    activeFile,
    setActiveFile,
    loading,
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
