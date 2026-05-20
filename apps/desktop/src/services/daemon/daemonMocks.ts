/**
 * Mock responses for UI development (VITE_MOCK_DAEMON=true).
 *
 * Commands that already support --json in the daemon get real data when Tauri
 * is available. All other commands use these mocks as the development fallback.
 * Mock data is clearly tagged via mockData: true in the result envelope.
 */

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

export function mockHealth(): DaemonHealth {
  return {
    status: "ok",
    service: "nexussim-daemon",
    version: "0.1.0",
    timestamp: new Date().toISOString(),
  };
}

export function mockEngines(): DaemonEnginesData {
  const engines = [
    "ProjectEngine", "HardwareGraphEngine", "ElectricalEngine",
    "PowerEngine", "PhysicalLayoutEngine", "ThermalCoolingEngine",
    "SimulationRuntimeEngine", "DiagnosticsEngine", "ToolchainEngine",
    "CodeHardwareInferenceEngine", "ComponentRegistryEngine",
    "FirmwareEngine", "NetworkEngine", "PluginEngine",
    "McpServerEngine", "ImportExportEngine",
  ];
  return {
    daemon: { version: "0.1.0" },
    engines: engines.map((name) => ({
      name, state: "Ready", version: "0.1.0", message: "",
    })),
  };
}

// ── Project ──────────────────────────────────────────────────────────────────

export function mockCreateProject(parentDir: string, name: string): CreateProjectData {
  return {
    projectPath: `${parentDir}/${name}`,
    manifest: {
      id: crypto.randomUUID(),
      name,
      createdAt: new Date().toISOString(),
    },
  };
}

export function mockOpenProject(projectPath: string): OpenProjectData {
  const name = projectPath.split(/[\\/]/).pop() ?? "project";
  return {
    projectPath,
    manifest: { id: crypto.randomUUID(), name, createdAt: "2026-01-01T00:00:00.000Z" },
  };
}

export function mockValidateProject(projectPath: string): ValidateProjectData {
  return { valid: true, projectPath, errors: [], warnings: [] };
}

// ── Component registry ───────────────────────────────────────────────────────

const MOCK_COMPONENTS = [
  { id: "board.esp32.devkit", name: "ESP32 DevKit V1", category: "Boards/MCU/ESP32" },
  { id: "sensor.hcsr04.generic", name: "HC-SR04 Ultrasonic Sensor", category: "Sensors/Distance/Ultrasonic" },
  { id: "actuator.servo.sg90", name: "SG90 Servo Motor", category: "Actuators/Servo" },
  { id: "output.led.generic", name: "Generic LED", category: "Outputs/LED" },
  { id: "input.button.generic", name: "Generic Button", category: "Inputs/Button" },
  { id: "power.battery.lipo-3s", name: "LiPo 3S Battery", category: "Power/Battery" },
  { id: "power.regulator.buck", name: "Buck Converter", category: "Power/Regulator" },
  { id: "actuator.dcmotor.generic", name: "Generic DC Motor", category: "Actuators/Motor/DC" },
  { id: "board.raspberrypi.4b", name: "Raspberry Pi 4B", category: "Boards/SBC/RPi" },
  { id: "cooling.fan.generic-5v", name: "Generic 5V Fan", category: "Cooling/Fan" },
];

export function mockListComponents(): ListComponentsData {
  return { components: MOCK_COMPONENTS };
}

export function mockSearchComponents(query: string): SearchComponentsData {
  const q = query.toLowerCase();
  const filtered = q
    ? MOCK_COMPONENTS.filter(
        (c) =>
          c.name.toLowerCase().includes(q) ||
          c.category.toLowerCase().includes(q) ||
          c.id.toLowerCase().includes(q),
      )
    : MOCK_COMPONENTS;
  return { components: filtered, totalCount: filtered.length };
}

export function mockShowComponent(componentId: string): ShowComponentData {
  return {
    component: {
      id: componentId,
      name: componentId === "sensor.hcsr04.generic" ? "HC-SR04 Ultrasonic Sensor" : componentId,
      category: "Sensors/Distance/Ultrasonic",
      description: "Low-cost ultrasonic distance sensor, 2–400 cm range.",
      simulationLevel: "functional",
      validationStatus: "official",
      tags: ["ultrasonic", "distance", "sensor"],
      pins: [
        { id: "VCC",  type: "power",    voltage: 5.0 },
        { id: "GND",  type: "ground",   voltage: 0.0 },
        { id: "TRIG", type: "digital",  voltage: 5.0 },
        { id: "ECHO", type: "digital",  voltage: 5.0 },
      ],
      validationIssues: [],
    },
  };
}

export function mockValidateComponents(): ValidateComponentsData {
  return { diagnostics: [], componentCount: MOCK_COMPONENTS.length };
}

// ── Electrical ───────────────────────────────────────────────────────────────

export function mockValidateElectrical(): ValidateElectricalData {
  return {
    valid: false,
    diagnostics: [
      {
        severity: "warning",
        code: "LOGIC_VOLTAGE_MISMATCH",
        message: "HC-SR04 ECHO outputs 5V but ESP32 GPIO 18 is 3.3V tolerant.",
        instanceId: "hcsr04_1",
      },
    ],
  };
}

export function mockListElectricalComponents(): ListElectricalComponentsData {
  return {
    components: [
      { instanceId: "esp32_1",  componentId: "board.esp32.devkit", displayName: "ESP32 DevKit" },
      { instanceId: "hcsr04_1", componentId: "sensor.hcsr04.generic", displayName: "HC-SR04" },
      { instanceId: "servo_1",  componentId: "actuator.servo.sg90", displayName: "SG90" },
      { instanceId: "led_1",    componentId: "output.led.generic", displayName: "Status LED" },
      { instanceId: "batt_1",   componentId: "power.battery.lipo-3s", displayName: "LiPo Battery" },
    ],
  };
}

export function mockListNets(): ListNetsData {
  return {
    nets: [
      {
        netId: "net_vcc",
        type: "power",
        name: "VCC",
        connections: [
          { instanceId: "batt_1", pin: "VOUT" },
          { instanceId: "esp32_1", pin: "VIN" },
        ],
      },
      {
        netId: "net_gnd",
        type: "ground",
        name: "GND",
        connections: [
          { instanceId: "batt_1", pin: "GND" },
          { instanceId: "esp32_1", pin: "GND" },
          { instanceId: "hcsr04_1", pin: "GND" },
        ],
      },
      {
        netId: "net_gpio18",
        type: "signal",
        name: "GPIO18",
        connections: [
          { instanceId: "esp32_1", pin: "GPIO18" },
          { instanceId: "hcsr04_1", pin: "ECHO" },
        ],
      },
    ],
  };
}

// ── Power ────────────────────────────────────────────────────────────────────

export function mockAnalyzePower(): AnalyzePowerData {
  return {
    analysis: { typicalCurrentA: 0.52, peakCurrentA: 1.1, estimatedRuntimeMinutes: 115 },
  };
}

export function mockValidatePower(): ValidatePowerData {
  return {
    diagnostics: [
      {
        severity: "warning",
        code: "SERVO_POWERED_FROM_MCU_RAIL",
        message: "SG90 servo is powered from the ESP32 3.3V rail.",
        reason: "The servo's peak current may exceed the ESP32 regulator limit.",
        suggestedFix: "Power the servo from the 5V rail through a buck converter.",
      },
    ],
  };
}

export function mockPowerReport(): PowerReportData {
  return {
    sources: [
      { instanceId: "batt_1", nominalVoltageV: 11.1, capacityMah: 1000, maxDischargeCurrentA: 10 },
    ],
    rails: [
      { railId: "rail_5v",  voltage: 5.0,  maxCurrentA: 2.0 },
      { railId: "rail_3v3", voltage: 3.3,  maxCurrentA: 0.5 },
    ],
    consumers: [
      { instanceId: "esp32_1",  typicalCurrentA: 0.08, peakCurrentA: 0.5 },
      { instanceId: "servo_1",  typicalCurrentA: 0.22, peakCurrentA: 0.75 },
      { instanceId: "hcsr04_1", typicalCurrentA: 0.015, peakCurrentA: 0.03 },
      { instanceId: "led_1",    typicalCurrentA: 0.02,  peakCurrentA: 0.02 },
    ],
    analysis: { typicalCurrentA: 0.52, peakCurrentA: 1.1, estimatedRuntimeMinutes: 115 },
    diagnostics: [],
  };
}

// ── Diagnostics ──────────────────────────────────────────────────────────────

export function mockDiagnosticsList(): DiagnosticsListData {
  return {
    diagnostics: [
      {
        severity: "warning",
        sourceEngine: "ElectricalEngine",
        category: "electrical",
        ruleId: "electrical.logic_voltage_mismatch",
        message: "HC-SR04 ECHO outputs 5V but ESP32 GPIO 18 is 3.3V tolerant.",
        reason: "The connected ESP32 pin is not 5V tolerant.",
        suggestedFix: "Add a voltage divider or logic level shifter.",
        affectedItems: ["hcsr04_1", "esp32_1", "net_gpio18"],
      },
      {
        severity: "warning",
        sourceEngine: "PowerEngine",
        category: "power",
        ruleId: "power.servo_on_mcu_rail",
        message: "SG90 servo powered from ESP32 3.3V rail.",
        reason: "Servo peak current may exceed MCU regulator limit.",
        suggestedFix: "Power servo from 5V rail.",
        affectedItems: ["servo_1"],
      },
    ],
  };
}

// ── Firmware ─────────────────────────────────────────────────────────────────

export function mockDetectFirmware(): DetectFirmwareData {
  return {
    discovered: [
      {
        projectPath: "firmware/esp32-distance-gate",
        framework: "platformio",
        detectedBoard: "esp32dev",
        sketchName: "main.cpp",
      },
    ],
    diagnostics: [],
  };
}

export function mockFirmwareTargets(): FirmwareTargetsData {
  return {
    targets: [
      {
        targetId: "target-esp32-1",
        instanceId: "esp32_1",
        framework: "platformio",
        board: "esp32dev",
        projectPath: "firmware/esp32-distance-gate",
      },
    ],
    diagnostics: [],
  };
}

export function mockBuildFirmware(): BuildFirmwareData {
  return {
    output: "[mock] Build successful.\n",
    artifactPath: "firmware/esp32-distance-gate/.pio/build/esp32dev/firmware.bin",
    diagnostics: [],
  };
}

// ── Simulation runtime ───────────────────────────────────────────────────────

const BASE_SNAPSHOT = {
  currentTick: 0,
  elapsedMs: 0,
  diagnostics: [] as [],
  recentEvents: [] as [],
  components: [
    { instanceId: "esp32_1",  simulationModel: "MCU",        supported: true },
    { instanceId: "hcsr04_1", simulationModel: "Ultrasonic", supported: true,
      ultrasonic: { distanceCm: 42.5 } },
    { instanceId: "servo_1",  simulationModel: "Servo",      supported: true,
      servo: { targetAngleDeg: 90 } },
    { instanceId: "led_1",    simulationModel: "LED",        supported: true,
      led: { on: false, brightness: 0 } },
    { instanceId: "batt_1",   simulationModel: "Battery",    supported: false },
  ],
};

export function mockRuntimeStart(): RuntimeStartData {
  return { snapshot: { ...BASE_SNAPSHOT, state: "Running", currentTick: 1, elapsedMs: 10 } };
}

export function mockRuntimeSnapshot(): RuntimeSnapshotData {
  return { snapshot: { ...BASE_SNAPSHOT, state: "NotStarted" } };
}

export function mockRuntimeTick(ms: number): RuntimeTickData {
  return {
    ticksAdvanced: ms,
    snapshot: {
      ...BASE_SNAPSHOT,
      state: "Running",
      currentTick: ms,
      elapsedMs: ms,
      recentEvents: [{ tick: 1, detail: "Simulation started." }],
    },
  };
}

// ── Network ──────────────────────────────────────────────────────────────────

export function mockValidateNetwork(): ValidateNetworkData {
  return { diagnostics: [] };
}

export function mockNetworkTopology(): NetworkTopologyData {
  return {
    networks: [
      { networkId: "net_wifi", type: "wifi", cidr: "192.168.1.0/24", gateway: "192.168.1.1" },
    ],
    nodes: [
      {
        instanceId: "esp32_1",
        role: "endpoint",
        interfaces: [{ name: "wlan0", networkId: "net_wifi", ip: "192.168.1.10" }],
      },
      {
        instanceId: "rpi_1",
        role: "controller",
        interfaces: [{ name: "wlan0", networkId: "net_wifi", ip: "192.168.1.20" }],
      },
    ],
  };
}

export function mockNetworkPath(fromId: string, toId: string): NetworkPathData {
  return {
    fromId,
    toId,
    path: { reachable: true, hops: [fromId, toId], estimatedLatencyMs: 1.2 },
  };
}

// ── Plugin ───────────────────────────────────────────────────────────────────

export function mockListPlugins(): ListPluginsData {
  return { plugins: [], diagnostics: [] };
}

export function mockDiscoverPlugins(): DiscoverPluginsData {
  return { discovered: [], diagnostics: [] };
}

export function mockValidatePlugins(): ValidatePluginsData {
  return { diagnostics: [] };
}

// ── MCP ──────────────────────────────────────────────────────────────────────

export function mockMcpListTools(): McpListToolsData {
  return {
    tools: [
      { name: "get_project_summary",  description: "Return NexusSim project summary." },
      { name: "get_diagnostics",      description: "Return all diagnostics for the project." },
      { name: "get_hardware_graph",   description: "Return the hardware graph topology." },
      { name: "get_physical_layout",  description: "Return the physical layout." },
      { name: "get_simulation_state", description: "Return current simulation runtime state." },
      { name: "get_power_report",     description: "Return the power analysis report." },
      { name: "get_component_list",   description: "List available components in the registry." },
      { name: "get_network_topology", description: "Return virtual network topology." },
      { name: "get_firmware_targets", description: "List firmware build targets." },
    ],
  };
}

export function mockMcpListResources(): McpListResourcesData {
  return {
    resources: [
      { uri: "nexussim://project/manifest",       description: "Project manifest JSON." },
      { uri: "nexussim://hardware/graph",          description: "Hardware graph JSON." },
      { uri: "nexussim://simulation/diagnostics",  description: "Saved diagnostics JSON." },
      { uri: "nexussim://simulation/runtime",      description: "Simulation runtime JSON." },
      { uri: "nexussim://physical/layout",         description: "Physical layout JSON." },
      { uri: "nexussim://network/topology",        description: "Network topology JSON." },
    ],
  };
}

export function mockMcpCall(_toolName: string): McpCallData {
  return { content: JSON.stringify({ result: "mock", note: "mock mode active" }) };
}

export function mockMcpReadResource(_uri: string): McpReadResourceData {
  return { content: JSON.stringify({ mock: true }) };
}

// ── Import / Export ──────────────────────────────────────────────────────────

export function mockExportProject(_projectPath: string, archivePath: string): ExportProjectData {
  return { outputPath: archivePath, filesCopied: 12, warnings: [] };
}

export function mockImportProject(archivePath: string, targetParentDir: string): ImportProjectData {
  const name = archivePath.split(/[\\/]/).pop()?.replace(/\.nxs$/, "") ?? "imported";
  return {
    importedProjectPath: `${targetParentDir}/${name}`,
    filesCopied: 12,
    warnings: [],
  };
}

export function mockExportDiagnostics(_projectPath: string, outputJson: string): ExportDiagnosticsData {
  return { outputPath: outputJson };
}
