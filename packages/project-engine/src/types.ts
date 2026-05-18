/**
 * NexusSim Project Engine Types
 */

export interface NexusProjectManifest {
  schemaVersion: string;
  project: {
    id: string;
    name: string;
    version: string;
    description?: string;
    author?: string;
    createdAt: string;
    modifiedAt: string;
  };
  hardwareGraph: {
    nodes: unknown[];
    connections: unknown[];
  };
  physicalLayout: {
    zones: unknown[];
    placements: unknown[];
  };
  firmware: {
    bindings: unknown[];
  };
  simulation: {
    defaultScenario: string;
    timeScale?: number;
  };
  metadata?: {
    generator?: string;
    generatorVersion?: string;
  };
}

export interface ProjectWorkspace {
  rootDir: string;
  manifestPath: string;
  hardwareDir: string;
  physicalDir: string;
  firmwareDir: string;
  simulationDir: string;
  componentsDir: string;
  logsDir: string;
  nexussimDir: string;
  cacheDir: string;
}

export interface CreateProjectOptions {
  name: string;
  directory: string;
  projectId?: string;
  overwrite?: boolean;
}

export interface OpenProjectOptions {
  directory: string;
}

export interface SaveProjectOptions {
  directory: string;
  manifest: NexusProjectManifest;
}

export interface ProjectValidationProblem {
  path: string;
  message: string;
}

export interface ProjectValidationResult {
  valid: boolean;
  problems: ProjectValidationProblem[];
}
