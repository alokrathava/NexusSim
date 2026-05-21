// Core result envelope — matches the daemon's JSON output contract.

export type DiagnosticSeverity = "fatal" | "error" | "warning" | "info" | "hint";

export interface DaemonError {
  code: string;
  message: string;
  details?: unknown;
}

export interface DaemonResult<T> {
  success: boolean;
  command: string;
  data: T | null;
  errors: DaemonError[];
  /** true when data comes from the mock layer, not the live daemon */
  mockData?: boolean;
}

/** Canonical diagnostic produced by any engine. */
export interface Diagnostic {
  id?: string;
  severity: DiagnosticSeverity;
  sourceEngine?: string;
  category?: string;
  code?: string;
  ruleId?: string;
  message: string;
  reason?: string;
  suggestedFix?: string;
  affectedItems?: string[];
}

// ── Daemon health ────────────────────────────────────────────────────────────

export interface DaemonHealth {
  status: "ok" | "degraded" | "error";
  service: string;
  version: string;
  timestamp: string;
}

export interface EngineStatus {
  name: string;
  state: string;
  version: string;
  message: string;
}

export interface DaemonEnginesData {
  daemon: { version: string };
  engines: EngineStatus[];
}

// ── Project ──────────────────────────────────────────────────────────────────

export interface ProjectManifest {
  id: string;
  name: string;
  version: string;
  createdAt: string;
  modifiedAt?: string;
}

/** Workspace directory paths returned by create-project --json. */
export interface ProjectWorkspaceDirs {
  hardwareDir: string;
  physicalDir: string;
  firmwareDir: string;
  simulationDir: string;
  componentsDir: string;
  pluginsDir: string;
  assetsDir: string;
}

/** Full workspace paths (dirs + engine-specific files) returned by open-project --json. */
export interface ProjectWorkspaceFiles extends ProjectWorkspaceDirs {
  topologyFile: string;
  schematicFile: string;
  physicalLayoutFile: string;
  runtimeFile: string;
  diagnosticsFile: string;
  networkFile: string;
  localComponentsFile: string;
  enabledPluginsFile: string;
}

export interface ProjectValidationSummary {
  valid: boolean;
  errors: string[];
  warnings: string[];
}

export interface CreateProjectData {
  projectPath: string;
  manifestPath: string;
  project: ProjectManifest;
  workspace: ProjectWorkspaceDirs;
}

export interface OpenProjectData {
  projectPath: string;
  manifestPath: string;
  project: ProjectManifest;
  workspace: ProjectWorkspaceFiles;
  validation: ProjectValidationSummary;
}

export interface ValidateProjectData {
  valid: boolean;
  projectPath: string;
  errors: string[];
  warnings: string[];
}

// ── Component registry ───────────────────────────────────────────────────────

export interface ComponentSummary {
  id: string;
  name: string;
  category: string;
}

export interface ComponentPin {
  id: string;
  type: string;
  voltage: number;
}

export interface ComponentDetail {
  id: string;
  name: string;
  category: string;
  description: string;
  simulationLevel: string;
  validationStatus: string;
  tags: string[];
  pins: ComponentPin[];
  validationIssues: string[];
}

export interface ListComponentsData {
  components: ComponentSummary[];
}

export interface SearchComponentsData {
  components: ComponentSummary[];
  totalCount: number;
}

export interface ShowComponentData {
  component: ComponentDetail;
}

export interface ValidateComponentsData {
  diagnostics: Diagnostic[];
  componentCount: number;
}

// ── Electrical ───────────────────────────────────────────────────────────────

export type ElectricalDiagnosticSeverity = "error" | "warning" | "info";

export interface ElectricalDiagnostic {
  severity: ElectricalDiagnosticSeverity;
  code: string;
  message: string;
  instanceId?: string;
  netId?: string;
}

export interface ValidateElectricalData {
  valid: boolean;
  diagnostics: ElectricalDiagnostic[];
}

export interface ElectricalComponentSummary {
  instanceId: string;
  componentId: string;
  displayName?: string;
}

export interface NetConnection {
  instanceId: string;
  pin: string;
}

export interface NetSummary {
  netId: string;
  type: string;
  name: string;
  connections: NetConnection[];
}

export interface ListElectricalComponentsData {
  components: ElectricalComponentSummary[];
}

export interface ListNetsData {
  nets: NetSummary[];
}

// ── Power ────────────────────────────────────────────────────────────────────

export interface PowerAnalysis {
  typicalCurrentA: number;
  peakCurrentA: number;
  estimatedRuntimeMinutes: number;
}

export type PowerDiagnosticSeverity = "error" | "warning" | "info";

export interface PowerDiagnostic {
  severity: PowerDiagnosticSeverity;
  code: string;
  message: string;
  reason?: string;
  suggestedFix?: string;
}

export interface PowerSource {
  instanceId: string;
  nominalVoltageV: number;
  capacityMah?: number;
  maxDischargeCurrentA?: number;
}

export interface VoltageRail {
  railId: string;
  voltage: number;
  maxCurrentA: number;
}

export interface PowerConsumer {
  instanceId: string;
  typicalCurrentA: number;
  peakCurrentA: number;
}

export interface AnalyzePowerData {
  analysis: PowerAnalysis;
}

export interface ValidatePowerData {
  diagnostics: PowerDiagnostic[];
}

export interface PowerReportData {
  sources: PowerSource[];
  rails: VoltageRail[];
  consumers: PowerConsumer[];
  analysis: PowerAnalysis;
  diagnostics: PowerDiagnostic[];
}

// ── Diagnostics ──────────────────────────────────────────────────────────────

export interface DiagnosticsSummaryData {
  total: number;
  fatal: number;
  errors: number;
  warnings: number;
  infos: number;
  hints: number;
  hasBlockers: boolean;
}

export interface DiagnosticsListData {
  diagnostics: Diagnostic[];
}

// ── Firmware ─────────────────────────────────────────────────────────────────

export type FirmwareFramework = "platformio" | "arduino" | "cmake" | "unknown";

export interface FirmwareProjectInfo {
  projectPath: string;
  framework: FirmwareFramework;
  detectedBoard?: string;
  sketchName?: string;
}

export type FirmwareDiagnosticSeverity = "error" | "warning" | "info";

export interface FirmwareDiagnostic {
  severity: FirmwareDiagnosticSeverity;
  code: string;
  message: string;
  reason?: string;
  suggestedFix?: string;
}

export interface DetectFirmwareData {
  discovered: FirmwareProjectInfo[];
  diagnostics: FirmwareDiagnostic[];
}

export interface FirmwareTarget {
  targetId: string;
  instanceId: string;
  framework: FirmwareFramework;
  board: string;
  projectPath: string;
  buildArtifact?: string;
}

export interface FirmwareTargetsData {
  targets: FirmwareTarget[];
  diagnostics: FirmwareDiagnostic[];
}

export interface BuildFirmwareData {
  output?: string;
  artifactPath?: string;
  diagnostics: FirmwareDiagnostic[];
}

// ── Simulation runtime ───────────────────────────────────────────────────────

export interface LedState { on: boolean; brightness: number; }
export interface ButtonState { pressed: boolean; }
export interface ServoState { targetAngleDeg: number; }
export interface DcMotorState { running: boolean; speed: number; }
export interface UltrasonicState { distanceCm: number; }

export interface ComponentRuntimeState {
  instanceId: string;
  simulationModel: string;
  supported: boolean;
  led?: LedState;
  button?: ButtonState;
  servo?: ServoState;
  dcMotor?: DcMotorState;
  ultrasonic?: UltrasonicState;
}

export interface RuntimeEvent { tick: number; detail: string; }

export type RuntimeDiagnosticSeverity = "error" | "warning" | "info";

export interface RuntimeDiagnostic {
  severity: RuntimeDiagnosticSeverity;
  code: string;
  message: string;
  suggestedFix?: string;
}

export type RuntimeState =
  | "NotStarted"
  | "Running"
  | "Paused"
  | "Stopped"
  | "Error";

export interface RuntimeSnapshot {
  state: RuntimeState;
  currentTick: number;
  elapsedMs: number;
  components: ComponentRuntimeState[];
  diagnostics: RuntimeDiagnostic[];
  recentEvents: RuntimeEvent[];
}

export interface RuntimeStartData { snapshot: RuntimeSnapshot; }

/** Flat snapshot returned by runtime-snapshot --json (JSON-native). */
export interface RuntimeSnapshotData {
  projectPath: string;
  state: RuntimeState;
  currentTick: number;
  elapsedMs: number;
  components: ComponentRuntimeState[];
  nets: unknown[];
  recentEvents: RuntimeEvent[];
  diagnostics: RuntimeDiagnostic[];
}

export interface RuntimeTickData { ticksAdvanced: number; snapshot: RuntimeSnapshot; }

// ── Network ──────────────────────────────────────────────────────────────────

export type NetworkInterfaceType =
  | "wifi" | "ethernet" | "can" | "uart" | "i2c" | "spi" | "unknown";

export interface NetworkInfo {
  networkId: string;
  type: NetworkInterfaceType;
  cidr: string;
  gateway: string;
}

export interface NetworkInterfaceInfo {
  name: string;
  networkId: string;
  ip: string;
}

export type NetworkNodeRole =
  | "controller" | "endpoint" | "router" | "gateway" | "unknown";

export interface NetworkNode {
  instanceId: string;
  role: NetworkNodeRole;
  interfaces: NetworkInterfaceInfo[];
}

export type NetworkDiagnosticSeverity = "error" | "warning" | "info";

export interface NetworkDiagnostic {
  severity: NetworkDiagnosticSeverity;
  code: string;
  message: string;
  reason?: string;
  suggestedFix?: string;
}

export interface ValidateNetworkData { diagnostics: NetworkDiagnostic[]; }

export interface NetworkTopologyData {
  projectPath: string;
  networks: NetworkInfo[];
  nodes: NetworkNode[];
  validation: {
    valid: boolean;
    diagnostics: NetworkDiagnostic[];
  };
}

export interface NetworkPath {
  reachable: boolean;
  hops: string[];
  estimatedLatencyMs: number;
}

export interface NetworkPathData {
  fromId: string;
  toId: string;
  path: NetworkPath;
}

// ── Plugin ───────────────────────────────────────────────────────────────────

export interface PluginSummary {
  pluginId: string;
  enabled: boolean;
  localPath: string;
  displayName?: string;
  version?: string;
  publisher?: string;
}

export type PluginDiagnosticSeverity = "error" | "warning" | "info";

export interface PluginDiagnostic {
  severity: PluginDiagnosticSeverity;
  code: string;
  message: string;
  reason?: string;
  suggestedFix?: string;
}

export interface ListPluginsData { plugins: PluginSummary[]; diagnostics: PluginDiagnostic[]; }
export interface DiscoverPluginsData { discovered: PluginSummary[]; diagnostics: PluginDiagnostic[]; }
export interface ValidatePluginsData { diagnostics: PluginDiagnostic[]; }

// ── MCP ──────────────────────────────────────────────────────────────────────

export interface McpTool { name: string; description: string; }
export interface McpResource { uri: string; description: string; }
export interface McpListToolsData { tools: McpTool[]; }
export interface McpListResourcesData { resources: McpResource[]; }
export interface McpCallData { content: string; }
export interface McpReadResourceData { content: string; }

// ── Import / Export ──────────────────────────────────────────────────────────

export interface ExportProjectData { outputPath: string; filesCopied: number; warnings: string[]; }
export interface ImportProjectData { importedProjectPath: string; filesCopied: number; warnings: string[]; }
export interface ExportDiagnosticsData { outputPath: string; }
