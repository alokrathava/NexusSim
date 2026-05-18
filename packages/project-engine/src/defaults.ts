/**
 * Default project values and manifest generation
 */

import { createId, isNonEmptyString } from "@nexussim/shared";
import type { NexusProjectManifest } from "./types";

export const DEFAULT_SCHEMA_VERSION = "0.1.0";
export const DEFAULT_PROJECT_VERSION = "0.1.0";
export const DEFAULT_GENERATOR = "nexussim-project-engine";
export const DEFAULT_GENERATOR_VERSION = "0.1.0";
export const DEFAULT_SIMULATION_TIMESCALE = 1.0;

export function createDefaultProjectManifest(
  name: string,
  projectId?: string
): NexusProjectManifest {
  const now = new Date().toISOString();
  const id = projectId || createId("project");

  return {
    schemaVersion: DEFAULT_SCHEMA_VERSION,
    project: {
      id,
      name,
      version: DEFAULT_PROJECT_VERSION,
      createdAt: now,
      modifiedAt: now,
    },
    hardwareGraph: {
      nodes: [],
      connections: [],
    },
    physicalLayout: {
      zones: [],
      placements: [],
    },
    firmware: {
      bindings: [],
    },
    simulation: {
      defaultScenario: "default",
      timeScale: DEFAULT_SIMULATION_TIMESCALE,
    },
    metadata: {
      generator: DEFAULT_GENERATOR,
      generatorVersion: DEFAULT_GENERATOR_VERSION,
    },
  };
}

export function sanitizeProjectName(name: string): string {
  if (!isNonEmptyString(name)) {
    return "";
  }
  return name.trim().substring(0, 200);
}
