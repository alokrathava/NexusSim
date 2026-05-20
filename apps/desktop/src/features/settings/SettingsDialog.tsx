import { useEffect, useState } from 'react'
import {
  X, Palette, FileText, Keyboard, Wrench, Cpu, Code2, Play,
  Puzzle, Bot, GitBranch, ArrowUpDown, AlertCircle, Settings2,
  CheckCircle2, AlertTriangle, XCircle, HelpCircle,
} from 'lucide-react'
import { clsx } from 'clsx'
import { useUIStore } from '@/stores/ui-store'

// ── Section IDs ────────────────────────────────────────────────────────────

type SectionId =
  | 'appearance'
  | 'editor'
  | 'keymap'
  | 'toolchains'
  | 'component-registry'
  | 'firmware'
  | 'simulation'
  | 'plugins-settings'
  | 'mcp-settings'
  | 'git-settings'
  | 'import-export'
  | 'diagnostics-settings'
  | 'advanced'

interface NavEntry {
  id: SectionId
  label: string
  icon: React.ReactNode
}

const NAV: NavEntry[] = [
  { id: 'appearance',           label: 'Appearance & Theme', icon: <Palette      size={14} /> },
  { id: 'editor',               label: 'Editor',             icon: <FileText     size={14} /> },
  { id: 'keymap',               label: 'Keymap',             icon: <Keyboard     size={14} /> },
  { id: 'toolchains',           label: 'Toolchains',         icon: <Wrench       size={14} /> },
  { id: 'component-registry',   label: 'Component Registry', icon: <Cpu          size={14} /> },
  { id: 'firmware',             label: 'Firmware',           icon: <Code2        size={14} /> },
  { id: 'simulation',           label: 'Simulation',         icon: <Play         size={14} /> },
  { id: 'plugins-settings',     label: 'Plugins',            icon: <Puzzle       size={14} /> },
  { id: 'mcp-settings',         label: 'MCP / AI Agents',    icon: <Bot          size={14} /> },
  { id: 'git-settings',         label: 'GitHub / Git',       icon: <GitBranch    size={14} /> },
  { id: 'import-export',        label: 'Import / Export',    icon: <ArrowUpDown  size={14} /> },
  { id: 'diagnostics-settings', label: 'Diagnostics',        icon: <AlertCircle  size={14} /> },
  { id: 'advanced',             label: 'Advanced',           icon: <Settings2    size={14} /> },
]

// ── Toolchain data ─────────────────────────────────────────────────────────

type ToolStatus = 'ok' | 'missing' | 'warning' | 'unknown'

interface Toolchain {
  group: string
  name: string
  status: ToolStatus
  version: string
  path: string
  requiredFor: string
  license: string
}

const TOOLCHAINS: Toolchain[] = [
  { group: 'Core',     name: 'NexusSim Daemon',   status: 'ok',      version: 'v0.1.0',  path: 'daemon/build/',     requiredFor: 'All engines',            license: 'Proprietary' },
  { group: 'Core',     name: 'C++ Engine Stack',   status: 'ok',      version: 'v0.1.0',  path: 'daemon/build/',     requiredFor: 'Simulation & validation', license: 'Proprietary' },
  { group: 'Core',     name: 'Component Registry', status: 'ok',      version: '14 comps',path: 'packages/component-registry', requiredFor: 'Hardware graph',  license: 'MIT' },
  { group: 'Firmware', name: 'PlatformIO Core',    status: 'ok',      version: '6.1.4',   path: 'C:/Users/platformio', requiredFor: 'Arduino/PIO builds',   license: 'Apache 2.0' },
  { group: 'Firmware', name: 'Arduino CLI',        status: 'missing', version: '—',       path: 'Not found',         requiredFor: 'Arduino builds',         license: 'GPL 2.0' },
  { group: 'Firmware', name: 'ESP-IDF',            status: 'missing', version: '—',       path: 'Not found',         requiredFor: 'Espressif IDF builds',   license: 'Apache 2.0' },
  { group: 'Build',    name: 'CMake',              status: 'ok',      version: '3.28.0',  path: 'C:/Program Files/CMake', requiredFor: 'C++ daemon build',  license: 'BSD' },
  { group: 'Build',    name: 'GCC / Clang',        status: 'ok',      version: '13.2.0',  path: 'C:/msys64/ucrt64/bin', requiredFor: 'C++ compilation',     license: 'GPL / MIT' },
  { group: 'Build',    name: 'Git',                status: 'ok',      version: '2.43.0',  path: 'C:/Program Files/Git', requiredFor: 'Version control',     license: 'GPL 2.0' },
  { group: 'Build',    name: 'Python',             status: 'ok',      version: '3.11.4',  path: 'C:/Python311/',     requiredFor: 'Tooling & scripts',      license: 'PSF' },
]

const STATUS_ICON: Record<ToolStatus, React.ReactNode> = {
  ok:      <CheckCircle2 size={13} className="text-nx-success" />,
  missing: <XCircle      size={13} className="text-nx-error" />,
  warning: <AlertTriangle size={13} className="text-nx-warning" />,
  unknown: <HelpCircle   size={13} className="text-nx-muted" />,
}

// ── Generic form helpers ───────────────────────────────────────────────────

function SettingRow({ label, description, children }: { label: string; description?: string; children: React.ReactNode }) {
  return (
    <div className="flex items-start justify-between gap-4 py-3 border-b border-nx-border/50">
      <div className="flex-1 min-w-0">
        <p className="text-sm text-nx-text-2">{label}</p>
        {description && <p className="text-[11px] text-nx-muted mt-0.5 leading-relaxed">{description}</p>}
      </div>
      <div className="shrink-0">{children}</div>
    </div>
  )
}

function Select({ value, onChange, options }: { value: string; onChange: (v: string) => void; options: string[] }) {
  return (
    <select
      value={value}
      onChange={(e) => onChange(e.target.value)}
      className="h-8 px-2 rounded border border-nx-border bg-nx-bg-2 text-nx-text-2 text-sm focus:outline-none focus:border-nx-blue"
    >
      {options.map((o) => <option key={o} value={o}>{o}</option>)}
    </select>
  )
}

function Toggle({ checked, onChange }: { checked: boolean; onChange: (v: boolean) => void }) {
  return (
    <button
      role="switch"
      aria-checked={checked}
      onClick={() => onChange(!checked)}
      className={clsx(
        'relative w-10 h-5 rounded-full transition-colors shrink-0',
        checked ? 'bg-nx-blue' : 'bg-nx-border',
      )}
    >
      <span
        className={clsx(
          'absolute top-0.5 w-4 h-4 bg-white rounded-full shadow transition-transform',
          checked ? 'translate-x-5' : 'translate-x-0.5',
        )}
      />
    </button>
  )
}

function TextInput({ value, onChange, placeholder }: { value: string; onChange: (v: string) => void; placeholder?: string }) {
  return (
    <input
      type="text"
      value={value}
      onChange={(e) => onChange(e.target.value)}
      placeholder={placeholder}
      className="h-8 px-2 w-64 rounded border border-nx-border bg-nx-bg-2 text-nx-text-2 text-sm focus:outline-none focus:border-nx-blue placeholder:text-nx-muted"
    />
  )
}

// ── Section content ────────────────────────────────────────────────────────

function AppearanceSection() {
  const [theme, setTheme] = useState('Dark (NexusSim)')
  const [font, setFont] = useState('JetBrains Mono')
  const [fontSize, setFontSize] = useState('13')
  const [density, setDensity] = useState('Compact')

  return (
    <div>
      <SectionHeader title="Appearance & Theme" />
      <SettingRow label="Theme" description="IDE color theme. Only dark themes are fully supported.">
        <Select value={theme} onChange={setTheme} options={['Dark (NexusSim)', 'Dark (High Contrast)', 'System Default']} />
      </SettingRow>
      <SettingRow label="Editor Font" description="Monospace font used in the code editor and terminals.">
        <Select value={font} onChange={setFont} options={['JetBrains Mono', 'Fira Code', 'Cascadia Code', 'Consolas']} />
      </SettingRow>
      <SettingRow label="Editor Font Size">
        <Select value={fontSize} onChange={setFontSize} options={['11', '12', '13', '14', '15', '16']} />
      </SettingRow>
      <SettingRow label="UI Density">
        <Select value={density} onChange={setDensity} options={['Compact', 'Comfortable']} />
      </SettingRow>
    </div>
  )
}

function EditorSection() {
  const [wordWrap, setWordWrap] = useState(false)
  const [tabSize, setTabSize] = useState('2')
  const [lineNumbers, setLineNumbers] = useState(true)
  const [minimap, setMinimap] = useState(false)

  return (
    <div>
      <SectionHeader title="Editor" />
      <SettingRow label="Word Wrap"><Toggle checked={wordWrap} onChange={setWordWrap} /></SettingRow>
      <SettingRow label="Tab Size"><Select value={tabSize} onChange={setTabSize} options={['2', '4', '8']} /></SettingRow>
      <SettingRow label="Line Numbers"><Toggle checked={lineNumbers} onChange={setLineNumbers} /></SettingRow>
      <SettingRow label="Minimap"><Toggle checked={minimap} onChange={setMinimap} /></SettingRow>
    </div>
  )
}

function KeymapSection() {
  const bindings = [
    { action: 'Build Firmware',         shortcut: 'Ctrl+Shift+B' },
    { action: 'Start Simulation',       shortcut: 'Ctrl+Shift+R' },
    { action: 'Toggle Bottom Panel',    shortcut: 'Ctrl+J' },
    { action: 'Open Problems Panel',    shortcut: 'Ctrl+Shift+P' },
    { action: 'Open Command Palette',   shortcut: 'Ctrl+K' },
    { action: 'Toggle Left Panel',      shortcut: 'Ctrl+B' },
    { action: 'Open Settings',          shortcut: 'Ctrl+,' },
  ]
  return (
    <div>
      <SectionHeader title="Keymap" description="Keyboard shortcuts. Customization is coming in a future release." />
      <div className="rounded border border-nx-border overflow-hidden">
        {bindings.map((b, i) => (
          <div key={i} className={clsx('flex items-center px-4 py-2 text-sm', i % 2 === 0 ? 'bg-nx-bg' : 'bg-nx-bg-2')}>
            <span className="flex-1 text-nx-text-2">{b.action}</span>
            <kbd className="px-2 py-0.5 rounded bg-nx-border text-nx-muted text-xs font-mono">{b.shortcut}</kbd>
          </div>
        ))}
      </div>
    </div>
  )
}

function ToolchainsSection() {
  const groups = [...new Set(TOOLCHAINS.map((t) => t.group))]
  return (
    <div>
      <SectionHeader
        title="Toolchains"
        description="NexusSim detects installed tools automatically. Install missing tools only when your selected firmware template requires them."
      />
      {groups.map((group) => (
        <div key={group} className="mb-6">
          <p className="text-xs text-nx-muted uppercase tracking-wider mb-2">{group}</p>
          <div className="rounded border border-nx-border overflow-hidden">
            <div className="grid text-[11px] text-nx-muted px-4 py-1.5 bg-nx-bg-2 border-b border-nx-border"
              style={{ gridTemplateColumns: '24px 1fr 80px 1fr 1fr 120px' }}>
              <span />
              <span>Tool</span>
              <span>Version</span>
              <span>Path</span>
              <span>Required for</span>
              <span>Actions</span>
            </div>
            {TOOLCHAINS.filter((t) => t.group === group).map((tc) => (
              <div
                key={tc.name}
                className="grid items-center px-4 py-2 text-xs border-b border-nx-border/50 last:border-0 hover:bg-nx-panel-hov"
                style={{ gridTemplateColumns: '24px 1fr 80px 1fr 1fr 120px' }}
              >
                <span>{STATUS_ICON[tc.status]}</span>
                <span className="text-nx-text-2 font-medium">{tc.name}</span>
                <span className={clsx('font-mono', tc.status === 'missing' ? 'text-nx-muted' : 'text-nx-text-2')}>
                  {tc.version}
                </span>
                <span className="text-nx-muted truncate font-mono text-[10px]" title={tc.path}>{tc.path}</span>
                <span className="text-nx-muted text-[11px]">{tc.requiredFor}</span>
                <div className="flex gap-1">
                  {tc.status === 'missing' ? (
                    <button className="px-2 h-5 rounded bg-nx-blue/20 text-nx-blue text-[10px] hover:bg-nx-blue/30 transition-colors">
                      Install
                    </button>
                  ) : (
                    <button className="px-2 h-5 rounded bg-nx-border text-nx-muted text-[10px] hover:bg-nx-panel-hov transition-colors">
                      Configure
                    </button>
                  )}
                  <button className="px-2 h-5 rounded bg-nx-border text-nx-muted text-[10px] hover:bg-nx-panel-hov transition-colors">
                    Detect
                  </button>
                </div>
              </div>
            ))}
          </div>
        </div>
      ))}
    </div>
  )
}

function ComponentRegistrySection() {
  const [registryPath, setRegistryPath] = useState('packages/component-registry')
  const [autoReload, setAutoReload] = useState(true)
  return (
    <div>
      <SectionHeader title="Component Registry" />
      <SettingRow label="Registry Path" description="Path to the component definition directory.">
        <TextInput value={registryPath} onChange={setRegistryPath} />
      </SettingRow>
      <SettingRow label="Auto-reload on change" description="Reload registry when definition files change.">
        <Toggle checked={autoReload} onChange={setAutoReload} />
      </SettingRow>
      <SettingRow label="Validation on load" description="Validate all component definitions against schema when loading.">
        <Toggle checked={true} onChange={() => undefined} />
      </SettingRow>
    </div>
  )
}

function FirmwareSection() {
  const [framework, setFramework] = useState('PlatformIO')
  const [defaultBoard, setDefaultBoard] = useState('esp32doit-devkit-v1')
  const [autoInference, setAutoInference] = useState(true)

  return (
    <div>
      <SectionHeader title="Firmware" />
      <SettingRow label="Default Framework">
        <Select value={framework} onChange={setFramework} options={['PlatformIO', 'Arduino CLI', 'ESP-IDF']} />
      </SettingRow>
      <SettingRow label="Default Board">
        <TextInput value={defaultBoard} onChange={setDefaultBoard} placeholder="board id" />
      </SettingRow>
      <SettingRow label="Code-to-hardware inference" description="Automatically detect hardware usage from firmware code.">
        <Toggle checked={autoInference} onChange={setAutoInference} />
      </SettingRow>
      <SettingRow label="Default inference mode" description="How to act on detected hardware. Always starts as Suggest Only.">
        <Select value="Suggest Only" onChange={() => undefined} options={['Suggest Only', 'Auto Add Safe', 'Full Auto']} />
      </SettingRow>
    </div>
  )
}

function SimulationSection() {
  const [profile, setProfile] = useState('Default')
  const [autoValidate, setAutoValidate] = useState(true)
  const [tickRate, setTickRate] = useState('100')

  return (
    <div>
      <SectionHeader title="Simulation" />
      <SettingRow label="Default Simulation Profile">
        <Select value={profile} onChange={setProfile} options={['Default', 'Low Power', 'Stress Test']} />
      </SettingRow>
      <SettingRow label="Auto-validate on simulation start" description="Run full electrical + physical + thermal validation before starting simulation.">
        <Toggle checked={autoValidate} onChange={setAutoValidate} />
      </SettingRow>
      <SettingRow label="Simulation tick rate (ms)">
        <Select value={tickRate} onChange={setTickRate} options={['10', '50', '100', '500', '1000']} />
      </SettingRow>
    </div>
  )
}

function PluginsSettingsSection() {
  const [discoverLocal, setDiscoverLocal] = useState(true)
  const [pluginDir, setPluginDir] = useState('plugins/')

  return (
    <div>
      <SectionHeader title="Plugins" />
      <SettingRow label="Local plugin directory" description="Directory to scan for locally installed plugins.">
        <TextInput value={pluginDir} onChange={setPluginDir} />
      </SettingRow>
      <SettingRow label="Auto-discover local plugins on startup">
        <Toggle checked={discoverLocal} onChange={setDiscoverLocal} />
      </SettingRow>
      <SettingRow label="Validate plugins on load" description="Validate plugin manifests against the plugin schema.">
        <Toggle checked={true} onChange={() => undefined} />
      </SettingRow>
      <p className="mt-4 text-xs text-nx-muted">Plugin marketplace is not yet available. Local plugins only.</p>
    </div>
  )
}

function McpSettingsSection() {
  const [enabled, setEnabled] = useState(true)
  const [port, setPort] = useState('7879')

  return (
    <div>
      <SectionHeader title="MCP / AI Agents" description="Configure how AI agents interact with NexusSim through the MCP protocol." />
      <SettingRow label="Enable MCP server">
        <Toggle checked={enabled} onChange={setEnabled} />
      </SettingRow>
      <SettingRow label="MCP server port" description="Port for the local MCP server. Binds to 127.0.0.1 only.">
        <TextInput value={port} onChange={setPort} placeholder="7879" />
      </SettingRow>
      <SettingRow label="Allow read-only tool calls" description="Allow AI agents to call read-only daemon tools.">
        <Toggle checked={true} onChange={() => undefined} />
      </SettingRow>
      <SettingRow label="Block path traversal" description="Block any tool call that attempts to access files outside the project directory.">
        <Toggle checked={true} onChange={() => undefined} />
      </SettingRow>
      <SettingRow label="Block command execution" description="Prevent AI agents from triggering arbitrary command execution.">
        <Toggle checked={true} onChange={() => undefined} />
      </SettingRow>
    </div>
  )
}

function GitSettingsSection() {
  const [gitPath, setGitPath] = useState('git')
  const [username, setUsername] = useState('')
  const [email, setEmail] = useState('')

  return (
    <div>
      <SectionHeader title="GitHub / Git" />
      <SettingRow label="Git executable path">
        <TextInput value={gitPath} onChange={setGitPath} placeholder="git" />
      </SettingRow>
      <SettingRow label="Author name" description="Used for commits made from the NexusSim Git panel.">
        <TextInput value={username} onChange={setUsername} placeholder="Your Name" />
      </SettingRow>
      <SettingRow label="Author email">
        <TextInput value={email} onChange={setEmail} placeholder="you@example.com" />
      </SettingRow>
      <p className="mt-4 text-xs text-nx-muted">
        GitHub authentication is not yet supported. Use the terminal for GitHub operations.
      </p>
    </div>
  )
}

function ImportExportSection() {
  const [includeComponents, setIncludeComponents] = useState(true)
  const [includeDiagnostics, setIncludeDiagnostics] = useState(true)
  const [exportFormat, setExportFormat] = useState('.nxs archive')

  return (
    <div>
      <SectionHeader title="Import / Export" />
      <SettingRow label="Default export format">
        <Select value={exportFormat} onChange={setExportFormat} options={['.nxs archive', 'JSON bundle', 'BOM CSV']} />
      </SettingRow>
      <SettingRow label="Include component definitions in export">
        <Toggle checked={includeComponents} onChange={setIncludeComponents} />
      </SettingRow>
      <SettingRow label="Include diagnostics in export">
        <Toggle checked={includeDiagnostics} onChange={setIncludeDiagnostics} />
      </SettingRow>
    </div>
  )
}

function DiagnosticsSettingsSection() {
  const [autoRun, setAutoRun] = useState(true)
  const [minSeverity, setMinSeverity] = useState('hint')

  return (
    <div>
      <SectionHeader title="Diagnostics" />
      <SettingRow label="Auto-run diagnostics on project change">
        <Toggle checked={autoRun} onChange={setAutoRun} />
      </SettingRow>
      <SettingRow label="Minimum severity to show in Problems Panel">
        <Select value={minSeverity} onChange={setMinSeverity} options={['hint', 'info', 'warning', 'error', 'fatal']} />
      </SettingRow>
      <SettingRow label="Show suggested fixes in Problems Panel">
        <Toggle checked={true} onChange={() => undefined} />
      </SettingRow>
    </div>
  )
}

function AdvancedSection() {
  const [daemonPort, setDaemonPort] = useState('7878')
  const [logLevel, setLogLevel] = useState('info')
  const [projectPath, setProjectPath] = useState('~/NexusSim/projects')

  return (
    <div>
      <SectionHeader title="Advanced" description="Change these settings only if you know what you are doing." />
      <SettingRow label="Default project location">
        <TextInput value={projectPath} onChange={setProjectPath} />
      </SettingRow>
      <SettingRow label="Daemon port" description="Local daemon listens on 127.0.0.1. Restart required.">
        <TextInput value={daemonPort} onChange={setDaemonPort} placeholder="7878" />
      </SettingRow>
      <SettingRow label="Daemon log level">
        <Select value={logLevel} onChange={setLogLevel} options={['trace', 'debug', 'info', 'warn', 'error']} />
      </SettingRow>
      <SettingRow label="Enable telemetry" description="Anonymous usage data. No project content is ever sent.">
        <Toggle checked={false} onChange={() => undefined} />
      </SettingRow>
    </div>
  )
}

const SECTION_CONTENT: Record<SectionId, React.ReactNode> = {
  'appearance':           <AppearanceSection />,
  'editor':               <EditorSection />,
  'keymap':               <KeymapSection />,
  'toolchains':           <ToolchainsSection />,
  'component-registry':   <ComponentRegistrySection />,
  'firmware':             <FirmwareSection />,
  'simulation':           <SimulationSection />,
  'plugins-settings':     <PluginsSettingsSection />,
  'mcp-settings':         <McpSettingsSection />,
  'git-settings':         <GitSettingsSection />,
  'import-export':        <ImportExportSection />,
  'diagnostics-settings': <DiagnosticsSettingsSection />,
  'advanced':             <AdvancedSection />,
}

// ── Section header ─────────────────────────────────────────────────────────

function SectionHeader({ title, description }: { title: string; description?: string }) {
  return (
    <div className="mb-6">
      <h2 className="text-base font-semibold text-nx-text">{title}</h2>
      {description && (
        <p className="text-sm text-nx-muted mt-1 leading-relaxed">{description}</p>
      )}
      <div className="mt-3 h-px bg-nx-border" />
    </div>
  )
}

// ── Settings dialog ────────────────────────────────────────────────────────

export function SettingsDialog() {
  const { toggleSettings } = useUIStore()
  const [activeSection, setActiveSection] = useState<SectionId>('appearance')

  useEffect(() => {
    function onKey(e: KeyboardEvent) {
      if (e.key === 'Escape') toggleSettings()
    }
    window.addEventListener('keydown', onKey)
    return () => window.removeEventListener('keydown', onKey)
  }, [toggleSettings])

  return (
    <div className="fixed inset-0 z-50 flex items-center justify-center bg-black/60 backdrop-blur-sm">
      <div className="flex w-[880px] h-[640px] max-w-[95vw] max-h-[90vh] rounded-xl bg-nx-panel border border-nx-border shadow-2xl overflow-hidden">

        {/* ── Left nav ──────────────────────────────────────────────────── */}
        <div className="w-[220px] shrink-0 flex flex-col bg-nx-bg-2 border-r border-nx-border overflow-hidden">
          <div className="flex items-center gap-2 px-4 h-12 border-b border-nx-border shrink-0">
            <Settings2 size={15} className="text-nx-blue" />
            <span className="text-sm font-semibold text-nx-text-2">Settings</span>
          </div>
          <nav className="flex-1 overflow-y-auto py-2">
            {NAV.map((entry) => {
              const active = activeSection === entry.id
              return (
                <button
                  key={entry.id}
                  onClick={() => setActiveSection(entry.id)}
                  className={clsx(
                    'w-full flex items-center gap-2.5 px-4 h-8 text-sm transition-colors select-none text-left',
                    active
                      ? 'bg-nx-blue/20 text-nx-blue'
                      : 'text-nx-muted hover:text-nx-text-2 hover:bg-nx-panel-hov',
                  )}
                >
                  <span className="shrink-0">{entry.icon}</span>
                  <span>{entry.label}</span>
                </button>
              )
            })}
          </nav>
          <div className="border-t border-nx-border px-4 py-2 text-[10px] text-nx-muted shrink-0">
            NexusSim v0.1.0
          </div>
        </div>

        {/* ── Content area ──────────────────────────────────────────────── */}
        <div className="flex-1 flex flex-col overflow-hidden">
          {/* Header */}
          <div className="flex items-center justify-between px-6 h-12 border-b border-nx-border shrink-0">
            <span className="text-sm font-medium text-nx-text-2">
              {NAV.find((e) => e.id === activeSection)?.label}
            </span>
            <button
              onClick={toggleSettings}
              className="w-7 h-7 flex items-center justify-center rounded text-nx-muted hover:text-nx-text hover:bg-nx-panel-hov transition-colors"
            >
              <X size={14} />
            </button>
          </div>

          {/* Scrollable content */}
          <div className="flex-1 overflow-y-auto px-6 py-4">
            {SECTION_CONTENT[activeSection]}
          </div>

          {/* Footer */}
          <div className="flex justify-end gap-2 px-6 py-3 border-t border-nx-border shrink-0">
            <button
              onClick={toggleSettings}
              className="px-4 h-8 rounded border border-nx-border text-sm text-nx-muted hover:text-nx-text-2 hover:bg-nx-panel-hov transition-colors"
            >
              Cancel
            </button>
            <button
              onClick={toggleSettings}
              className="px-4 h-8 rounded bg-nx-blue text-nx-bg text-sm font-medium hover:bg-sky-400 transition-colors"
            >
              Apply & Close
            </button>
          </div>
        </div>
      </div>
    </div>
  )
}
