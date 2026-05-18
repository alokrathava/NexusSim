/**
 * Project manifest validation
 */

import type {
  NexusProjectManifest,
  ProjectValidationProblem,
  ProjectValidationResult,
} from "./types";

export function validateProjectManifest(
  manifest: unknown
): ProjectValidationResult {
  const problems: ProjectValidationProblem[] = [];

  if (!manifest || typeof manifest !== "object") {
    return {
      valid: false,
      problems: [{ path: "$", message: "Manifest must be an object" }],
    };
  }

  const m = manifest as Record<string, unknown>;

  if (typeof m.schemaVersion !== "string" || !m.schemaVersion) {
    problems.push({
      path: "$.schemaVersion",
      message: "schemaVersion must be a non-empty string",
    });
  } else if (!isValidSemver(m.schemaVersion)) {
    problems.push({
      path: "$.schemaVersion",
      message: "schemaVersion must be a valid semver (e.g., 0.1.0)",
    });
  }

  if (!isValidProjectObject(m.project)) {
    problems.push({
      path: "$.project",
      message: "project must be an object with id, name, and version",
    });
  } else {
    const projectProblems = validateProjectMember(m.project);
    problems.push(...projectProblems);
  }

  if (!isValidHardwareGraph(m.hardwareGraph)) {
    problems.push({
      path: "$.hardwareGraph",
      message: "hardwareGraph must be an object with nodes and connections",
    });
  }

  if (!isValidPhysicalLayout(m.physicalLayout)) {
    problems.push({
      path: "$.physicalLayout",
      message: "physicalLayout must be an object with zones and placements",
    });
  }

  if (!isValidFirmware(m.firmware)) {
    problems.push({
      path: "$.firmware",
      message: "firmware must be an object with bindings array",
    });
  }

  if (!isValidSimulation(m.simulation)) {
    problems.push({
      path: "$.simulation",
      message: "simulation must be an object with defaultScenario",
    });
  }

  return {
    valid: problems.length === 0,
    problems,
  };
}

function isValidSemver(version: string): boolean {
  return /^\d+\.\d+\.\d+(-[a-z0-9.-]+)?$/i.test(version);
}

function isValidProjectObject(project: unknown): project is object {
  if (!project || typeof project !== "object") {
    return false;
  }

  const p = project as Record<string, unknown>;
  return (
    typeof p.id === "string" &&
    p.id.length > 0 &&
    /^[a-z0-9][a-z0-9-]*$/.test(p.id) &&
    typeof p.name === "string" &&
    p.name.length > 0 &&
    p.name.length <= 200 &&
    typeof p.version === "string" &&
    p.version.length > 0 &&
    isValidSemver(p.version)
  );
}

function validateProjectMember(
  project: unknown
): ProjectValidationProblem[] {
  const problems: ProjectValidationProblem[] = [];
  if (typeof project !== "object" || !project) return problems;

  const p = project as Record<string, unknown>;

  if (typeof p.id !== "string" || !p.id) {
    problems.push({
      path: "$.project.id",
      message: "id must be a non-empty string",
    });
  } else if (!/^[a-z0-9][a-z0-9-]*$/.test(p.id)) {
    problems.push({
      path: "$.project.id",
      message:
        "id must start with lowercase letter/number and contain only lowercase, numbers, and hyphens",
    });
  }

  if (typeof p.name !== "string" || !p.name) {
    problems.push({
      path: "$.project.name",
      message: "name must be a non-empty string",
    });
  } else if (p.name.length > 200) {
    problems.push({
      path: "$.project.name",
      message: "name must be 200 characters or less",
    });
  }

  if (typeof p.version !== "string" || !p.version) {
    problems.push({
      path: "$.project.version",
      message: "version must be a non-empty string",
    });
  } else if (!isValidSemver(p.version)) {
    problems.push({
      path: "$.project.version",
      message: "version must be valid semver (e.g., 0.1.0)",
    });
  }

  if (typeof p.createdAt !== "string" || !p.createdAt) {
    problems.push({
      path: "$.project.createdAt",
      message: "createdAt must be an ISO 8601 date string",
    });
  } else if (isNaN(Date.parse(p.createdAt))) {
    problems.push({
      path: "$.project.createdAt",
      message: "createdAt must be a valid ISO 8601 date string",
    });
  }

  if (typeof p.modifiedAt !== "string" || !p.modifiedAt) {
    problems.push({
      path: "$.project.modifiedAt",
      message: "modifiedAt must be an ISO 8601 date string",
    });
  } else if (isNaN(Date.parse(p.modifiedAt))) {
    problems.push({
      path: "$.project.modifiedAt",
      message: "modifiedAt must be a valid ISO 8601 date string",
    });
  }

  return problems;
}

function isValidHardwareGraph(graph: unknown): boolean {
  if (!graph || typeof graph !== "object") {
    return false;
  }

  const g = graph as Record<string, unknown>;
  return Array.isArray(g.nodes) && Array.isArray(g.connections);
}

function isValidPhysicalLayout(layout: unknown): boolean {
  if (!layout || typeof layout !== "object") {
    return false;
  }

  const l = layout as Record<string, unknown>;
  return Array.isArray(l.zones) && Array.isArray(l.placements);
}

function isValidFirmware(firmware: unknown): boolean {
  if (!firmware || typeof firmware !== "object") {
    return false;
  }

  const f = firmware as Record<string, unknown>;
  return Array.isArray(f.bindings);
}

function isValidSimulation(simulation: unknown): boolean {
  if (!simulation || typeof simulation !== "object") {
    return false;
  }

  const s = simulation as Record<string, unknown>;
  return typeof s.defaultScenario === "string" && s.defaultScenario.length > 0;
}
