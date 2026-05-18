/**
 * Project workspace path resolution
 */

import * as path from "path";
import type { ProjectWorkspace } from "./types";
import { ProjectEngineError } from "./errors";

export function resolveProjectPaths(directory: string): ProjectWorkspace {
  if (!directory || typeof directory !== "string") {
    throw new ProjectEngineError(
      "Project directory must be a non-empty string",
      "INVALID_PROJECT_DIRECTORY"
    );
  }

  const rootDir = path.normalize(path.resolve(directory));

  return {
    rootDir,
    manifestPath: path.join(rootDir, "nexus.project.json"),
    hardwareDir: path.join(rootDir, "hardware"),
    physicalDir: path.join(rootDir, "physical"),
    firmwareDir: path.join(rootDir, "firmware"),
    simulationDir: path.join(rootDir, "simulation"),
    componentsDir: path.join(rootDir, "components"),
    logsDir: path.join(rootDir, "logs"),
    nexussimDir: path.join(rootDir, ".nexussim"),
    cacheDir: path.join(rootDir, ".nexussim", "cache"),
  };
}
