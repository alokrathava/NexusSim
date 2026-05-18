/**
 * NexusSim Project Engine
 *
 * Public API for project creation, opening, saving, and validation.
 */

export * from "./types";
export * from "./errors";
export * from "./projectEngine";
export { resolveProjectPaths } from "./projectPaths";
export {
  pathExists,
  isDirectory,
  ensureDir,
  readJsonFile,
  writeJsonFile,
  safeWriteJsonFile,
} from "./projectFileSystem";
export {
  createDefaultProjectManifest,
  sanitizeProjectName,
  DEFAULT_SCHEMA_VERSION,
  DEFAULT_PROJECT_VERSION,
  DEFAULT_GENERATOR,
  DEFAULT_GENERATOR_VERSION,
  DEFAULT_SIMULATION_TIMESCALE,
} from "./defaults";
export { validateProjectManifest } from "./projectValidation";
