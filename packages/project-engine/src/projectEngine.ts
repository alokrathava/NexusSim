/**
 * NexusSim Project Engine
 *
 * Main API for creating, opening, saving, and managing projects.
 */

import type {
  CreateProjectOptions,
  NexusProjectManifest,
  OpenProjectOptions,
  ProjectWorkspace,
  SaveProjectOptions,
} from "./types";
import { ProjectEngineError } from "./errors";
import { resolveProjectPaths } from "./projectPaths";
import {
  pathExists,
  isDirectory,
  ensureDir,
  readJsonFile,
  safeWriteJsonFile,
} from "./projectFileSystem";
import {
  createDefaultProjectManifest,
  sanitizeProjectName,
} from "./defaults";
import { validateProjectManifest } from "./projectValidation";

export async function createProject(
  options: CreateProjectOptions
): Promise<{ workspace: ProjectWorkspace; manifest: NexusProjectManifest }> {
  const { name, directory, projectId, overwrite } = options;

  const sanitizedName = sanitizeProjectName(name);
  if (!sanitizedName) {
    throw new ProjectEngineError(
      "Project name must be a non-empty string",
      "INVALID_PROJECT_NAME"
    );
  }

  const workspace = resolveProjectPaths(directory);

  const exists = await pathExists(workspace.rootDir);
  if (exists && !overwrite) {
    throw new ProjectEngineError(
      `Project directory already exists: ${workspace.rootDir}`,
      "PROJECT_ALREADY_EXISTS",
      { directory: workspace.rootDir }
    );
  }

  await ensureDir(workspace.hardwareDir);
  await ensureDir(workspace.physicalDir);
  await ensureDir(workspace.firmwareDir);
  await ensureDir(workspace.simulationDir);
  await ensureDir(workspace.componentsDir);
  await ensureDir(workspace.logsDir);
  await ensureDir(workspace.cacheDir);

  const manifest = createDefaultProjectManifest(sanitizedName, projectId);

  const validationResult = validateProjectManifest(manifest);
  if (!validationResult.valid) {
    throw new ProjectEngineError(
      `Invalid default manifest structure: ${validationResult.problems.map((p) => p.message).join("; ")}`,
      "MANIFEST_VALIDATION_FAILED",
      { problems: validationResult.problems }
    );
  }

  await safeWriteJsonFile(workspace.manifestPath, manifest);

  const rereadManifest = await readJsonFile(workspace.manifestPath);
  const revalidation = validateProjectManifest(rereadManifest);
  if (!revalidation.valid) {
    throw new ProjectEngineError(
      "Failed to validate written manifest",
      "MANIFEST_VALIDATION_FAILED",
      { problems: revalidation.problems }
    );
  }

  return {
    workspace,
    manifest: manifest as NexusProjectManifest,
  };
}

export async function openProject(
  options: OpenProjectOptions
): Promise<{ workspace: ProjectWorkspace; manifest: NexusProjectManifest }> {
  const { directory } = options;

  const workspace = resolveProjectPaths(directory);

  const exists = await pathExists(workspace.rootDir);
  if (!exists) {
    throw new ProjectEngineError(
      `Project directory does not exist: ${workspace.rootDir}`,
      "PROJECT_NOT_FOUND",
      { directory: workspace.rootDir }
    );
  }

  const isDir = await isDirectory(workspace.rootDir);
  if (!isDir) {
    throw new ProjectEngineError(
      `Project path is not a directory: ${workspace.rootDir}`,
      "PROJECT_NOT_FOUND",
      { directory: workspace.rootDir }
    );
  }

  const manifestExists = await pathExists(workspace.manifestPath);
  if (!manifestExists) {
    throw new ProjectEngineError(
      `Project manifest not found: ${workspace.manifestPath}`,
      "MANIFEST_NOT_FOUND",
      { path: workspace.manifestPath }
    );
  }

  const manifestData = await readJsonFile(workspace.manifestPath);

  const validationResult = validateProjectManifest(manifestData);
  if (!validationResult.valid) {
    throw new ProjectEngineError(
      `Invalid project manifest: ${validationResult.problems.map((p) => p.message).join("; ")}`,
      "MANIFEST_VALIDATION_FAILED",
      { problems: validationResult.problems }
    );
  }

  return {
    workspace,
    manifest: manifestData as NexusProjectManifest,
  };
}

export async function saveProject(
  options: SaveProjectOptions
): Promise<void> {
  const { directory, manifest } = options;

  const validationResult = validateProjectManifest(manifest);
  if (!validationResult.valid) {
    throw new ProjectEngineError(
      `Cannot save invalid manifest: ${validationResult.problems.map((p) => p.message).join("; ")}`,
      "MANIFEST_VALIDATION_FAILED",
      { problems: validationResult.problems }
    );
  }

  const workspace = resolveProjectPaths(directory);

  const updated = {
    ...manifest,
    project: {
      ...manifest.project,
      modifiedAt: new Date().toISOString(),
    },
  };

  await safeWriteJsonFile(workspace.manifestPath, updated);
}

export { resolveProjectPaths };
