/**
 * NexusSim Schema Package
 *
 * Exports shared data contracts for NexusSim projects, components,
 * hardware graphs, physical layouts, and diagnostics.
 */

export type Severity = 'error' | 'warning' | 'info' | 'hint';
export type ProblemCategory =
  | 'code'
  | 'build'
  | 'board'
  | 'pin'
  | 'wiring'
  | 'protocol'
  | 'power'
  | 'battery'
  | 'current'
  | 'thermal'
  | 'cooling'
  | 'network'
  | 'firmware_binding'
  | 'simulation'
  | 'physical_layout'
  | 'safety'
  | 'manufacturing';

export type PinType =
  | 'power'
  | 'ground'
  | 'gpio'
  | 'pwm'
  | 'uart'
  | 'i2c'
  | 'spi'
  | 'can'
  | 'analog';

export type ConnectionType = 'wire' | 'power' | 'ground' | 'data';
export type SimulationLevel = 'functional' | 'behavioral' | 'register-accurate' | 'none';
export type ValidationStatus = 'official' | 'community' | 'experimental';
export type Layer = 'bottom' | 'middle' | 'top' | 'front' | 'side' | 'rear';

export interface ProjectManifest {
  schemaVersion: string;
  project: {
    id: string;
    name: string;
    version: string;
    description?: string;
    author?: string;
    createdAt?: string;
    modifiedAt?: string;
  };
  hardwareGraph: HardwareGraph;
  physicalLayout: PhysicalLayout;
  firmware: {
    bindings?: FirmwareBinding[];
  };
  simulation: {
    defaultScenario?: string;
    timeScale?: number;
  };
}

export interface Pin {
  id: string;
  name: string;
  type: PinType;
  voltage?: number;
  maxCurrent?: number;
  tolerance?: string;
}

export interface ComponentDefinition {
  id: string;
  name: string;
  category: string;
  description?: string;
  simulationLevel: SimulationLevel;
  pins: Pin[];
  electrical: {
    operatingVoltage?: number;
    maxCurrent?: number;
    quiescentCurrent?: number;
    peakCurrent?: number;
    powerConsumption?: number;
  };
  physical: {
    dimensions?: {
      length?: number;
      width?: number;
      height?: number;
    };
    mass?: number;
    mounting?: string;
  };
  thermal?: {
    operatingTemperature?: {
      min?: number;
      max?: number;
    };
    thermalResistance?: number;
    dissipation?: number;
  };
  visual?: {
    icon?: string;
    color?: string;
  };
  validation: {
    status: ValidationStatus;
    issues?: string[];
  };
}

export interface HardwareGraphNode {
  id: string;
  componentId: string;
  label?: string;
  config?: Record<string, unknown>;
  metadata?: Record<string, unknown>;
}

export interface HardwareGraphConnection {
  id: string;
  fromNodeId: string;
  fromPinId?: string;
  toNodeId: string;
  toPinId?: string;
  type?: ConnectionType;
  label?: string;
  properties?: Record<string, unknown>;
}

export interface HardwareGraph {
  nodes: HardwareGraphNode[];
  connections: HardwareGraphConnection[];
}

export interface PhysicalZone {
  id: string;
  name: string;
  description?: string;
  layer?: Layer;
  bounds?: {
    x?: number;
    y?: number;
    width?: number;
    height?: number;
  };
  purpose?: string;
}

export interface Position {
  x?: number;
  y?: number;
  z?: number;
}

export interface Rotation {
  x?: number;
  y?: number;
  z?: number;
}

export interface Scale {
  x?: number;
  y?: number;
  z?: number;
}

export interface PhysicalPlacement {
  id: string;
  componentInstanceId: string;
  zoneId: string;
  position?: Position;
  rotation?: Rotation;
  scale?: Scale;
}

export interface PhysicalConstraint {
  id: string;
  type:
    | 'center_of_gravity'
    | 'weight_balance'
    | 'thermal_clearance'
    | 'cable_routing'
    | 'sensor_direction'
    | 'sensor_fov'
    | 'vibration_isolation';
  description?: string;
}

export interface PhysicalLayout {
  zones: PhysicalZone[];
  placements: PhysicalPlacement[];
  constraints?: PhysicalConstraint[];
}

export interface Problem {
  id: string;
  severity: Severity;
  category: ProblemCategory;
  message: string;
  reason?: string;
  suggestedFix?: string;
  ruleId: string;
  affectedNodes?: string[];
  affectedConnections?: string[];
  affectedFiles?: string[];
  affectedPins?: string[];
  lineNumber?: number;
  context?: Record<string, unknown>;
}

export interface FirmwareBinding {
  id: string;
  nodeId: string;
  codeFile: string;
}

// Schema file paths
export const SCHEMA_PATHS = {
  PROJECT: 'schemas/project.schema.json',
  COMPONENT: 'schemas/component.schema.json',
  PROBLEM: 'schemas/problem.schema.json',
  HARDWARE_GRAPH: 'schemas/hardware-graph.schema.json',
  PHYSICAL_LAYOUT: 'schemas/physical-layout.schema.json',
} as const;
