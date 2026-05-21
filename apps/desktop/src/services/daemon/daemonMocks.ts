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
  ComponentDetail,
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
  const projectPath = `${parentDir}/${name}`;
  return {
    projectPath,
    manifestPath: `${projectPath}/nexus.project.json`,
    project: {
      id: crypto.randomUUID(),
      name,
      version: "0.1.0",
      createdAt: new Date().toISOString(),
      modifiedAt: new Date().toISOString(),
    },
    workspace: {
      hardwareDir:    `${projectPath}/hardware`,
      physicalDir:    `${projectPath}/physical`,
      firmwareDir:    `${projectPath}/firmware`,
      simulationDir:  `${projectPath}/simulation`,
      componentsDir:  `${projectPath}/components`,
      pluginsDir:     `${projectPath}/plugins`,
      assetsDir:      `${projectPath}/assets`,
    },
  };
}

export function mockOpenProject(projectPath: string): OpenProjectData {
  const name = projectPath.split(/[\\/]/).pop() ?? "project";
  return {
    projectPath,
    manifestPath: `${projectPath}/nexus.project.json`,
    project: {
      id: crypto.randomUUID(),
      name,
      version: "0.1.0",
      createdAt: "2026-01-01T00:00:00.000Z",
      modifiedAt: new Date().toISOString(),
    },
    workspace: {
      hardwareDir:        `${projectPath}/hardware`,
      physicalDir:        `${projectPath}/physical`,
      firmwareDir:        `${projectPath}/firmware`,
      simulationDir:      `${projectPath}/simulation`,
      componentsDir:      `${projectPath}/components`,
      pluginsDir:         `${projectPath}/plugins`,
      assetsDir:          `${projectPath}/assets`,
      topologyFile:       `${projectPath}/hardware/topology.json`,
      schematicFile:      `${projectPath}/hardware/schematic.json`,
      physicalLayoutFile: `${projectPath}/physical/physical-layout.json`,
      runtimeFile:        `${projectPath}/simulation/runtime.json`,
      diagnosticsFile:    `${projectPath}/simulation/diagnostics.json`,
      networkFile:        `${projectPath}/simulation/network.json`,
      localComponentsFile:`${projectPath}/components/local-components.json`,
      enabledPluginsFile: `${projectPath}/plugins/enabled-plugins.json`,
    },
    validation: { valid: true, errors: [], warnings: [] },
  };
}

export function mockValidateProject(projectPath: string): ValidateProjectData {
  return { valid: true, projectPath, errors: [], warnings: [] };
}

// ── Component registry ───────────────────────────────────────────────────────

const MOCK_COMPONENTS = [
  // Boards
  { id: "board.esp32.devkit",       name: "ESP32 DevKit V1",          category: "Boards/MCU/ESP32" },
  { id: "board.esp32s3.devkit",     name: "ESP32-S3 DevKit",           category: "Boards/MCU/ESP32" },
  { id: "board.raspberrypi.4b",     name: "Raspberry Pi 4B",           category: "Boards/SBC/RPi" },
  { id: "board.arduino.uno",        name: "Arduino Uno R3",            category: "Boards/MCU/Arduino" },
  // Sensors
  { id: "sensor.hcsr04.generic",    name: "HC-SR04 Ultrasonic",        category: "Sensors/Distance/Ultrasonic" },
  { id: "sensor.dht22.generic",     name: "DHT22 Temp/Humidity",       category: "Sensors/Environmental" },
  { id: "sensor.mpu6050.generic",   name: "MPU-6050 IMU 6-Axis",       category: "Sensors/Motion/IMU" },
  { id: "input.button.generic",     name: "Push Button",               category: "Sensors/Input/Button" },
  // Actuators
  { id: "actuator.servo.sg90",      name: "SG90 Servo Motor",          category: "Actuators/Servo" },
  { id: "actuator.dcmotor.generic", name: "Generic DC Motor",          category: "Actuators/Motor/DC" },
  { id: "actuator.stepper.28byj48", name: "28BYJ-48 Stepper Motor",    category: "Actuators/Motor/Stepper" },
  { id: "output.led.generic",       name: "Generic LED",               category: "Actuators/LED" },
  // Power
  { id: "power.battery.lipo-3s",    name: "LiPo 3S Battery",           category: "Power/Battery" },
  { id: "power.battery.lipo-2s",    name: "LiPo 2S Battery",           category: "Power/Battery" },
  { id: "power.regulator.buck",     name: "Buck Converter (5V/3A)",    category: "Power/Regulator" },
  { id: "power.bms.generic-3s",     name: "BMS Module 3S 10A",         category: "Power/BMS" },
  // Drivers
  { id: "driver.motordriver.l298n",   name: "L298N Dual Motor Driver",  category: "Drivers/MotorDriver" },
  { id: "driver.motordriver.tb6612",  name: "TB6612FNG Motor Driver",   category: "Drivers/MotorDriver" },
  // Network
  { id: "network.wifi.esp8266",     name: "ESP8266 Wi-Fi Module",      category: "Network/WiFi" },
  { id: "network.ethernet.enc28j60",name: "ENC28J60 Ethernet",         category: "Network/Ethernet" },
  // Displays
  { id: "display.oled.ssd1306",     name: "SSD1306 OLED 128×64",       category: "Displays/OLED" },
  { id: "display.lcd.16x2",         name: "LCD 16×2 HD44780",          category: "Displays/LCD" },
  // Mechanical
  { id: "mechanical.wheel.generic", name: "Generic Rubber Wheel",      category: "Mechanical/Wheel" },
  { id: "mechanical.chassis.2wd",   name: "2WD Robot Chassis",         category: "Mechanical/Chassis" },
  { id: "mechanical.fan.5v",        name: "Generic 5V Cooling Fan",    category: "Mechanical/Cooling" },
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

const COMPONENT_DETAIL_MAP: Record<string, ComponentDetail> = {
  "board.esp32.devkit": {
    id: "board.esp32.devkit",
    name: "ESP32 DevKit V1",
    category: "Boards/MCU/ESP32",
    description: "Dual-core Xtensa LX6 @ 240 MHz. Wi-Fi 802.11 b/g/n + BLE 4.2. 4 MB flash. 38 GPIO pins, 18× ADC, 3× UART, 2× I2C, 4× SPI, 16× PWM.",
    simulationLevel: "functional",
    validationStatus: "official",
    tags: ["mcu", "wifi", "ble", "esp32", "platformio"],
    pins: [
      { id: "VIN",   type: "power",   voltage: 5.0 },
      { id: "3V3",   type: "power",   voltage: 3.3 },
      { id: "GND",   type: "ground",  voltage: 0.0 },
      { id: "GPIO4", type: "digital", voltage: 3.3 },
      { id: "GPIO5", type: "digital", voltage: 3.3 },
      { id: "GPIO18",type: "digital", voltage: 3.3 },
      { id: "GPIO19",type: "digital", voltage: 3.3 },
      { id: "GPIO23",type: "digital", voltage: 3.3 },
    ],
    validationIssues: [],
  },
  "board.raspberrypi.4b": {
    id: "board.raspberrypi.4b",
    name: "Raspberry Pi 4B",
    category: "Boards/SBC/RPi",
    description: "Quad-core Cortex-A72 @ 1.5 GHz. 2/4/8 GB LPDDR4. USB 3.0, Gigabit Ethernet, Wi-Fi, BLE, dual HDMI, 40-pin GPIO.",
    simulationLevel: "placeholder",
    validationStatus: "official",
    tags: ["sbc", "linux", "rpi", "wifi", "ethernet"],
    pins: [
      { id: "5V",    type: "power",   voltage: 5.0 },
      { id: "3V3",   type: "power",   voltage: 3.3 },
      { id: "GND",   type: "ground",  voltage: 0.0 },
      { id: "GPIO2", type: "digital", voltage: 3.3 },
      { id: "GPIO3", type: "digital", voltage: 3.3 },
    ],
    validationIssues: [],
  },
  "sensor.hcsr04.generic": {
    id: "sensor.hcsr04.generic",
    name: "HC-SR04 Ultrasonic",
    category: "Sensors/Distance/Ultrasonic",
    description: "Low-cost ultrasonic distance sensor. Range: 2–400 cm. Trigger pulse: 10 µs. ECHO outputs 5V — use a logic level shifter with 3.3V MCUs.",
    simulationLevel: "functional",
    validationStatus: "official",
    tags: ["ultrasonic", "distance", "sensor", "5v"],
    pins: [
      { id: "VCC",  type: "power",   voltage: 5.0 },
      { id: "GND",  type: "ground",  voltage: 0.0 },
      { id: "TRIG", type: "digital", voltage: 5.0 },
      { id: "ECHO", type: "digital", voltage: 5.0 },
    ],
    validationIssues: ["ECHO pin outputs 5V — not directly 3.3V tolerant."],
  },
  "actuator.servo.sg90": {
    id: "actuator.servo.sg90",
    name: "SG90 Servo Motor",
    category: "Actuators/Servo",
    description: "Micro servo, 0–180° rotation. Control via 50 Hz PWM (1–2 ms pulse). Supply: 4.8–6V, 500 mA stall. Do not power from MCU 3.3V rail.",
    simulationLevel: "functional",
    validationStatus: "official",
    tags: ["servo", "pwm", "actuator"],
    pins: [
      { id: "VCC",    type: "power",   voltage: 5.0 },
      { id: "GND",    type: "ground",  voltage: 0.0 },
      { id: "SIGNAL", type: "pwm",     voltage: 5.0 },
    ],
    validationIssues: [],
  },
  "actuator.dcmotor.generic": {
    id: "actuator.dcmotor.generic",
    name: "Generic DC Motor",
    category: "Actuators/Motor/DC",
    description: "Generic brushed DC motor. Requires a motor driver (L298N, TB6612) — never connect directly to MCU GPIO. Control via PWM + direction pins.",
    simulationLevel: "functional",
    validationStatus: "official",
    tags: ["motor", "dc", "actuator", "driver-required"],
    pins: [
      { id: "M+", type: "power",  voltage: 12.0 },
      { id: "M-", type: "ground", voltage: 0.0 },
    ],
    validationIssues: ["Requires motor driver — do not connect directly to GPIO."],
  },
  "output.led.generic": {
    id: "output.led.generic",
    name: "Generic LED",
    category: "Actuators/LED",
    description: "Generic 5 mm LED. Forward voltage ~2V, forward current 20 mA. Always use a current-limiting resistor (e.g. 220Ω at 5V, 100Ω at 3.3V).",
    simulationLevel: "functional",
    validationStatus: "official",
    tags: ["led", "output", "indicator", "resistor-required"],
    pins: [
      { id: "ANODE",   type: "digital", voltage: 3.3 },
      { id: "CATHODE", type: "ground",  voltage: 0.0 },
    ],
    validationIssues: [],
  },
  "power.battery.lipo-3s": {
    id: "power.battery.lipo-3s",
    name: "LiPo 3S Battery",
    category: "Power/Battery",
    description: "Lithium Polymer 3-cell (3S) battery. Nominal 11.1V, full charge 12.6V. Always use with a BMS module. Capacity typically 1000–5000 mAh.",
    simulationLevel: "placeholder",
    validationStatus: "official",
    tags: ["battery", "lipo", "3s", "power"],
    pins: [
      { id: "VOUT", type: "power",  voltage: 11.1 },
      { id: "GND",  type: "ground", voltage: 0.0 },
    ],
    validationIssues: [],
  },
  "power.regulator.buck": {
    id: "power.regulator.buck",
    name: "Buck Converter (5V/3A)",
    category: "Power/Regulator",
    description: "Step-down DC-DC buck converter. Input: 7–40V. Output: adjustable or fixed 5V, up to 3A. Efficiency ~90%. Use to power 5V rails from battery.",
    simulationLevel: "placeholder",
    validationStatus: "official",
    tags: ["buck", "regulator", "5v", "power"],
    pins: [
      { id: "VIN",  type: "power",  voltage: 12.0 },
      { id: "GND",  type: "ground", voltage: 0.0 },
      { id: "VOUT", type: "power",  voltage: 5.0 },
    ],
    validationIssues: [],
  },
  "driver.motordriver.l298n": {
    id: "driver.motordriver.l298n",
    name: "L298N Dual Motor Driver",
    category: "Drivers/MotorDriver",
    description: "H-bridge dual motor driver. Controls 2 DC motors or 1 stepper. Input: 5–35V motor supply, 5V logic. Max 2A per channel, 3A peak. Control via IN1–IN4 + ENA/ENB PWM.",
    simulationLevel: "functional",
    validationStatus: "official",
    tags: ["motor-driver", "h-bridge", "l298n", "driver"],
    pins: [
      { id: "VCC",  type: "power",   voltage: 5.0 },
      { id: "GND",  type: "ground",  voltage: 0.0 },
      { id: "VS",   type: "power",   voltage: 12.0 },
      { id: "IN1",  type: "digital", voltage: 5.0 },
      { id: "IN2",  type: "digital", voltage: 5.0 },
      { id: "IN3",  type: "digital", voltage: 5.0 },
      { id: "IN4",  type: "digital", voltage: 5.0 },
      { id: "ENA",  type: "pwm",     voltage: 5.0 },
      { id: "ENB",  type: "pwm",     voltage: 5.0 },
      { id: "OUTA1",type: "power",   voltage: 12.0 },
      { id: "OUTA2",type: "power",   voltage: 12.0 },
      { id: "OUTB1",type: "power",   voltage: 12.0 },
      { id: "OUTB2",type: "power",   voltage: 12.0 },
    ],
    validationIssues: [],
  },
  "display.oled.ssd1306": {
    id: "display.oled.ssd1306",
    name: "SSD1306 OLED 128×64",
    category: "Displays/OLED",
    description: "128×64 monochrome OLED display. I2C interface (address 0x3C or 0x3D). Supply: 3.3–5V. Low power, no backlight. Widely supported in Arduino/ESP32.",
    simulationLevel: "placeholder",
    validationStatus: "official",
    tags: ["oled", "display", "i2c", "ssd1306"],
    pins: [
      { id: "VCC", type: "power",   voltage: 3.3 },
      { id: "GND", type: "ground",  voltage: 0.0 },
      { id: "SDA", type: "i2c",     voltage: 3.3 },
      { id: "SCL", type: "i2c",     voltage: 3.3 },
    ],
    validationIssues: [],
  },
};

export function mockShowComponent(componentId: string): ShowComponentData {
  const known = COMPONENT_DETAIL_MAP[componentId];
  if (known) return { component: known };

  const summary = MOCK_COMPONENTS.find((c) => c.id === componentId);
  return {
    component: {
      id: componentId,
      name: summary?.name ?? componentId,
      category: summary?.category ?? "Unknown",
      description: "No detailed description available for this component.",
      simulationLevel: "none",
      validationStatus: "community",
      tags: [],
      pins: [],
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

export function mockRuntimeSnapshot(projectPath: string): RuntimeSnapshotData {
  return {
    projectPath,
    nets: [],
    ...BASE_SNAPSHOT,
    state: "NotStarted",
    currentTick: 0,
    elapsedMs: 0,
  };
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

export function mockNetworkTopology(projectPath: string): NetworkTopologyData {
  return {
    projectPath,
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
    validation: { valid: true, diagnostics: [] },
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
