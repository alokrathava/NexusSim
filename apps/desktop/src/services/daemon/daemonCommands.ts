/**
 * Typed adapter functions for every nexussim_daemon command.
 *
 * JSON-native commands (supported by the daemon's --json flag):
 *   validate-project, validate-electrical, validate-all, diagnostics-summary,
 *   --health, --engines
 *
 * All other commands return text output from the daemon when live, or mock data
 * when VITE_MOCK_DAEMON=true. Non-JSON commands are marked @experimental.
 *
 * Security: args are passed as discrete arrays — never concatenated shell strings.
 * Project files are never written from TypeScript; all mutations route through daemon.
 */

import { invokeDaemon, isMockMode } from "./daemonClient";
import { makeSuccessResult, notImplementedResult } from "./daemonErrors";
import type { DaemonResult } from "./daemonTypes";
import type {
  DaemonHealth,
  DaemonEnginesData,
  CreateProjectData,
  OpenProjectData,
  ValidateProjectData,
  ListComponentsData,
  SearchComponentsData,
  ShowComponentData,
  ValidateComponentsData,
  ValidateElectricalData,
  ListElectricalComponentsData,
  ListNetsData,
  AnalyzePowerData,
  ValidatePowerData,
  PowerReportData,
  DiagnosticsSummaryData,
  DiagnosticsListData,
  DetectFirmwareData,
  FirmwareTargetsData,
  BuildFirmwareData,
  RuntimeStartData,
  RuntimeSnapshotData,
  RuntimeTickData,
  ValidateNetworkData,
  NetworkTopologyData,
  NetworkPathData,
  ListPluginsData,
  DiscoverPluginsData,
  ValidatePluginsData,
  McpListToolsData,
  McpListResourcesData,
  McpCallData,
  McpReadResourceData,
  ExportProjectData,
  ImportProjectData,
  ExportDiagnosticsData,
} from "./daemonTypes";
import * as mocks from "./daemonMocks";

// ── Daemon health (JSON-native) ───────────────────────────────────────────────

export async function daemonHealth(): Promise<DaemonResult<DaemonHealth>> {
  if (isMockMode()) return makeSuccessResult("--health", mocks.mockHealth(), true);
  return invokeDaemon<DaemonHealth>("--health");
}

export async function daemonEngines(): Promise<DaemonResult<DaemonEnginesData>> {
  if (isMockMode()) return makeSuccessResult("--engines", mocks.mockEngines(), true);
  return invokeDaemon<DaemonEnginesData>("--engines");
}

// ── Project ───────────────────────────────────────────────────────────────────

/**
 * @experimental Daemon output is human-readable text; mock is used in dev.
 */
export async function createProject(
  parentDir: string,
  name: string,
): Promise<DaemonResult<CreateProjectData>> {
  if (isMockMode()) {
    return makeSuccessResult("create-project", mocks.mockCreateProject(parentDir, name), true);
  }
  // Daemon does not yet emit JSON for this command; return placeholder.
  return notImplementedResult("create-project");
}

/**
 * @experimental Daemon output is human-readable text; mock is used in dev.
 */
export async function openProject(
  projectPath: string,
): Promise<DaemonResult<OpenProjectData>> {
  if (isMockMode()) {
    return makeSuccessResult("open-project", mocks.mockOpenProject(projectPath), true);
  }
  return notImplementedResult("open-project");
}

/** JSON-native via --json flag. */
export async function validateProject(
  projectPath: string,
): Promise<DaemonResult<ValidateProjectData>> {
  if (isMockMode()) {
    return makeSuccessResult("validate-project", mocks.mockValidateProject(projectPath), true);
  }
  return invokeDaemon<ValidateProjectData>("validate-project", [projectPath]);
}

// ── Component registry ────────────────────────────────────────────────────────

/**
 * @experimental Daemon output is human-readable text; mock is used in dev.
 */
export async function listComponents(
  registryPath?: string,
): Promise<DaemonResult<ListComponentsData>> {
  if (isMockMode()) return makeSuccessResult("list-components", mocks.mockListComponents(), true);
  const args = registryPath ? ["--registry", registryPath] : [];
  return invokeDaemon<ListComponentsData>("list-components", args);
}

/**
 * @experimental Daemon output is human-readable text; mock is used in dev.
 */
export async function searchComponents(
  query: string,
  options?: { category?: string; tag?: string; pinType?: string; registryPath?: string },
): Promise<DaemonResult<SearchComponentsData>> {
  if (isMockMode()) {
    return makeSuccessResult("search-components", mocks.mockSearchComponents(query), true);
  }
  const args: string[] = [];
  if (options?.category)    { args.push("--category", options.category); }
  if (options?.tag)         { args.push("--tag", options.tag); }
  if (options?.pinType)     { args.push("--pin-type", options.pinType); }
  if (query)                { args.push("--name", query); }
  if (options?.registryPath){ args.push("--registry", options.registryPath); }
  return invokeDaemon<SearchComponentsData>("search-components", args);
}

/**
 * @experimental Daemon output is human-readable text; mock is used in dev.
 */
export async function showComponent(
  componentId: string,
  registryPath?: string,
): Promise<DaemonResult<ShowComponentData>> {
  if (isMockMode()) {
    return makeSuccessResult("show-component", mocks.mockShowComponent(componentId), true);
  }
  const args = registryPath
    ? [componentId, "--registry", registryPath]
    : [componentId];
  return invokeDaemon<ShowComponentData>("show-component", args);
}

/**
 * @experimental Daemon output is human-readable text; mock is used in dev.
 */
export async function validateComponents(
  projectPath: string,
  registryPath?: string,
): Promise<DaemonResult<ValidateComponentsData>> {
  if (isMockMode()) {
    return makeSuccessResult("validate-components", mocks.mockValidateComponents(), true);
  }
  const args = registryPath
    ? [projectPath, "--registry", registryPath]
    : [projectPath];
  return invokeDaemon<ValidateComponentsData>("validate-components", args);
}

// ── Electrical ────────────────────────────────────────────────────────────────

/** JSON-native via --json flag. */
export async function validateElectrical(
  projectPath: string,
  registryPath?: string,
): Promise<DaemonResult<ValidateElectricalData>> {
  if (isMockMode()) {
    return makeSuccessResult("validate-electrical", mocks.mockValidateElectrical(), true);
  }
  const args = registryPath
    ? [projectPath, "--registry", registryPath]
    : [projectPath];
  return invokeDaemon<ValidateElectricalData>("validate-electrical", args);
}

/**
 * @experimental Daemon output is human-readable text; mock is used in dev.
 */
export async function listElectricalComponents(
  projectPath: string,
): Promise<DaemonResult<ListElectricalComponentsData>> {
  if (isMockMode()) {
    return makeSuccessResult(
      "list-electrical-components",
      mocks.mockListElectricalComponents(),
      true,
    );
  }
  return invokeDaemon<ListElectricalComponentsData>(
    "list-electrical-components",
    [projectPath],
  );
}

/**
 * @experimental Daemon output is human-readable text; mock is used in dev.
 */
export async function listNets(
  projectPath: string,
): Promise<DaemonResult<ListNetsData>> {
  if (isMockMode()) {
    return makeSuccessResult("list-nets", mocks.mockListNets(), true);
  }
  return invokeDaemon<ListNetsData>("list-nets", [projectPath]);
}

// ── Power ─────────────────────────────────────────────────────────────────────

/**
 * @experimental Daemon output is human-readable text; mock is used in dev.
 */
export async function analyzePower(
  projectPath: string,
  registryPath?: string,
): Promise<DaemonResult<AnalyzePowerData>> {
  if (isMockMode()) {
    return makeSuccessResult("analyze-power", mocks.mockAnalyzePower(), true);
  }
  const args = registryPath
    ? [projectPath, "--registry", registryPath]
    : [projectPath];
  return invokeDaemon<AnalyzePowerData>("analyze-power", args);
}

/**
 * @experimental Daemon output is human-readable text; mock is used in dev.
 */
export async function validatePower(
  projectPath: string,
  registryPath?: string,
): Promise<DaemonResult<ValidatePowerData>> {
  if (isMockMode()) {
    return makeSuccessResult("validate-power", mocks.mockValidatePower(), true);
  }
  const args = registryPath
    ? [projectPath, "--registry", registryPath]
    : [projectPath];
  return invokeDaemon<ValidatePowerData>("validate-power", args);
}

/**
 * @experimental Daemon output is human-readable text; mock is used in dev.
 */
export async function powerReport(
  projectPath: string,
  registryPath?: string,
): Promise<DaemonResult<PowerReportData>> {
  if (isMockMode()) {
    return makeSuccessResult("power-report", mocks.mockPowerReport(), true);
  }
  const args = registryPath
    ? [projectPath, "--registry", registryPath]
    : [projectPath];
  return invokeDaemon<PowerReportData>("power-report", args);
}

// ── Diagnostics ───────────────────────────────────────────────────────────────

/**
 * Run all engines, aggregate diagnostics, persist to simulation/diagnostics.json.
 * JSON-native via --json flag.
 */
export async function validateAll(
  projectPath: string,
  registryPath?: string,
): Promise<DaemonResult<DiagnosticsSummaryData>> {
  if (isMockMode()) {
    return makeSuccessResult("validate-all", {
      total: 2, fatal: 0, errors: 0, warnings: 2, infos: 0, hints: 0, hasBlockers: false,
    }, true);
  }
  const args = registryPath
    ? [projectPath, "--registry", registryPath]
    : [projectPath];
  return invokeDaemon<DiagnosticsSummaryData>("validate-all", args);
}

/**
 * @experimental Daemon output is human-readable text; mock is used in dev.
 */
export async function diagnostics(
  projectPath: string,
): Promise<DaemonResult<DiagnosticsListData>> {
  if (isMockMode()) {
    return makeSuccessResult("diagnostics", mocks.mockDiagnosticsList(), true);
  }
  return invokeDaemon<DiagnosticsListData>("diagnostics", [projectPath]);
}

/** JSON-native via --json flag. */
export async function diagnosticsSummary(
  projectPath: string,
): Promise<DaemonResult<DiagnosticsSummaryData>> {
  if (isMockMode()) {
    return makeSuccessResult("diagnostics-summary", {
      total: 2, fatal: 0, errors: 0, warnings: 2, infos: 0, hints: 0, hasBlockers: false,
    }, true);
  }
  return invokeDaemon<DiagnosticsSummaryData>("diagnostics-summary", [projectPath]);
}

/**
 * @experimental Daemon output is human-readable text; mock is used in dev.
 */
export async function clearDiagnostics(
  projectPath: string,
): Promise<DaemonResult<null>> {
  if (isMockMode()) return makeSuccessResult("clear-diagnostics", null, true);
  return invokeDaemon<null>("clear-diagnostics", [projectPath]);
}

// ── Firmware ──────────────────────────────────────────────────────────────────

/**
 * @experimental Daemon output is human-readable text; mock is used in dev.
 */
export async function detectFirmware(
  projectPath: string,
): Promise<DaemonResult<DetectFirmwareData>> {
  if (isMockMode()) {
    return makeSuccessResult("detect-firmware", mocks.mockDetectFirmware(), true);
  }
  return invokeDaemon<DetectFirmwareData>("detect-firmware", [projectPath]);
}

/**
 * @experimental Daemon output is human-readable text; mock is used in dev.
 */
export async function firmwareTargets(
  projectPath: string,
): Promise<DaemonResult<FirmwareTargetsData>> {
  if (isMockMode()) {
    return makeSuccessResult("firmware-targets", mocks.mockFirmwareTargets(), true);
  }
  return invokeDaemon<FirmwareTargetsData>("firmware-targets", [projectPath]);
}

/**
 * @experimental Daemon output is human-readable text; mock is used in dev.
 * Triggers an actual build — confirm user intent in the UI before calling.
 */
export async function buildFirmware(
  projectPath: string,
  targetId: string,
): Promise<DaemonResult<BuildFirmwareData>> {
  if (isMockMode()) {
    return makeSuccessResult("build-firmware", mocks.mockBuildFirmware(), true);
  }
  return invokeDaemon<BuildFirmwareData>("build-firmware", [projectPath, targetId]);
}

// ── Simulation runtime ────────────────────────────────────────────────────────

/**
 * @experimental Daemon output is human-readable text; mock is used in dev.
 */
export async function runtimeStart(
  projectPath: string,
): Promise<DaemonResult<RuntimeStartData>> {
  if (isMockMode()) {
    return makeSuccessResult("runtime-start", mocks.mockRuntimeStart(), true);
  }
  return invokeDaemon<RuntimeStartData>("runtime-start", [projectPath]);
}

/**
 * @experimental Daemon output is human-readable text; mock is used in dev.
 */
export async function runtimeSnapshot(
  projectPath: string,
): Promise<DaemonResult<RuntimeSnapshotData>> {
  if (isMockMode()) {
    return makeSuccessResult("runtime-snapshot", mocks.mockRuntimeSnapshot(), true);
  }
  return invokeDaemon<RuntimeSnapshotData>("runtime-snapshot", [projectPath]);
}

/**
 * @experimental Daemon output is human-readable text; mock is used in dev.
 */
export async function runtimeTick(
  projectPath: string,
  ms: number,
): Promise<DaemonResult<RuntimeTickData>> {
  if (isMockMode()) {
    return makeSuccessResult("runtime-tick", mocks.mockRuntimeTick(ms), true);
  }
  return invokeDaemon<RuntimeTickData>("runtime-tick", [projectPath, String(ms)]);
}

// ── Network ───────────────────────────────────────────────────────────────────

/**
 * @experimental Daemon output is human-readable text; mock is used in dev.
 */
export async function validateNetwork(
  projectPath: string,
): Promise<DaemonResult<ValidateNetworkData>> {
  if (isMockMode()) {
    return makeSuccessResult("validate-network", mocks.mockValidateNetwork(), true);
  }
  return invokeDaemon<ValidateNetworkData>("validate-network", [projectPath]);
}

/**
 * @experimental Daemon output is human-readable text; mock is used in dev.
 */
export async function networkTopology(
  projectPath: string,
): Promise<DaemonResult<NetworkTopologyData>> {
  if (isMockMode()) {
    return makeSuccessResult("network-topology", mocks.mockNetworkTopology(), true);
  }
  return invokeDaemon<NetworkTopologyData>("network-topology", [projectPath]);
}

/**
 * @experimental Daemon output is human-readable text; mock is used in dev.
 */
export async function networkPath(
  projectPath: string,
  fromId: string,
  toId: string,
): Promise<DaemonResult<NetworkPathData>> {
  if (isMockMode()) {
    return makeSuccessResult("network-path", mocks.mockNetworkPath(fromId, toId), true);
  }
  return invokeDaemon<NetworkPathData>("network-path", [projectPath, fromId, toId]);
}

// ── Plugin ────────────────────────────────────────────────────────────────────

/**
 * @experimental Daemon output is human-readable text; mock is used in dev.
 */
export async function listPlugins(
  projectPath: string,
): Promise<DaemonResult<ListPluginsData>> {
  if (isMockMode()) {
    return makeSuccessResult("list-plugins", mocks.mockListPlugins(), true);
  }
  return invokeDaemon<ListPluginsData>("list-plugins", [projectPath]);
}

/**
 * @experimental Daemon output is human-readable text; mock is used in dev.
 */
export async function discoverPlugins(
  pluginDirectory: string,
): Promise<DaemonResult<DiscoverPluginsData>> {
  if (isMockMode()) {
    return makeSuccessResult("discover-plugins", mocks.mockDiscoverPlugins(), true);
  }
  return invokeDaemon<DiscoverPluginsData>("discover-plugins", [pluginDirectory]);
}

/**
 * @experimental Daemon output is human-readable text; mock is used in dev.
 */
export async function validatePlugins(
  projectPath: string,
): Promise<DaemonResult<ValidatePluginsData>> {
  if (isMockMode()) {
    return makeSuccessResult("validate-plugins", mocks.mockValidatePlugins(), true);
  }
  return invokeDaemon<ValidatePluginsData>("validate-plugins", [projectPath]);
}

// ── MCP ───────────────────────────────────────────────────────────────────────

/**
 * @experimental Daemon output is human-readable text; mock is used in dev.
 */
export async function mcpListTools(
  projectPath: string,
): Promise<DaemonResult<McpListToolsData>> {
  if (isMockMode()) {
    return makeSuccessResult("mcp-list-tools", mocks.mockMcpListTools(), true);
  }
  return invokeDaemon<McpListToolsData>("mcp-list-tools", [projectPath]);
}

/**
 * @experimental Daemon output is human-readable text; mock is used in dev.
 */
export async function mcpListResources(
  projectPath: string,
): Promise<DaemonResult<McpListResourcesData>> {
  if (isMockMode()) {
    return makeSuccessResult("mcp-list-resources", mocks.mockMcpListResources(), true);
  }
  return invokeDaemon<McpListResourcesData>("mcp-list-resources", [projectPath]);
}

/**
 * @experimental Daemon output is human-readable text; mock is used in dev.
 * inputJson must be a pre-serialized JSON string — never built via string concatenation.
 */
export async function mcpCall(
  projectPath: string,
  toolName: string,
  inputJson: string,
): Promise<DaemonResult<McpCallData>> {
  if (isMockMode()) {
    return makeSuccessResult("mcp-call", mocks.mockMcpCall(toolName), true);
  }
  return invokeDaemon<McpCallData>("mcp-call", [projectPath, toolName, inputJson]);
}

/**
 * @experimental Daemon output is human-readable text; mock is used in dev.
 */
export async function mcpReadResource(
  projectPath: string,
  uri: string,
): Promise<DaemonResult<McpReadResourceData>> {
  if (isMockMode()) {
    return makeSuccessResult("mcp-read-resource", mocks.mockMcpReadResource(uri), true);
  }
  return invokeDaemon<McpReadResourceData>("mcp-read-resource", [projectPath, uri]);
}

// ── Import / Export ───────────────────────────────────────────────────────────

/**
 * @experimental Daemon output is human-readable text; mock is used in dev.
 */
export async function exportProject(
  projectPath: string,
  archivePath: string,
): Promise<DaemonResult<ExportProjectData>> {
  if (isMockMode()) {
    return makeSuccessResult("export-project", mocks.mockExportProject(projectPath, archivePath), true);
  }
  return invokeDaemon<ExportProjectData>("export-project", [projectPath, archivePath]);
}

/**
 * @experimental Daemon output is human-readable text; mock is used in dev.
 */
export async function importProject(
  archivePath: string,
  targetParentDir: string,
): Promise<DaemonResult<ImportProjectData>> {
  if (isMockMode()) {
    return makeSuccessResult(
      "import-project",
      mocks.mockImportProject(archivePath, targetParentDir),
      true,
    );
  }
  return invokeDaemon<ImportProjectData>("import-project", [archivePath, targetParentDir]);
}

/**
 * @experimental Daemon output is human-readable text; mock is used in dev.
 */
export async function exportDiagnostics(
  projectPath: string,
  outputJson: string,
): Promise<DaemonResult<ExportDiagnosticsData>> {
  if (isMockMode()) {
    return makeSuccessResult(
      "export-diagnostics",
      mocks.mockExportDiagnostics(projectPath, outputJson),
      true,
    );
  }
  return invokeDaemon<ExportDiagnosticsData>("export-diagnostics", [projectPath, outputJson]);
}
