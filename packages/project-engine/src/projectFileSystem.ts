/**
 * File system utilities for project operations
 */

import * as fs from "fs";
import * as path from "path";
import { ProjectEngineError } from "./errors";

export async function pathExists(filePath: string): Promise<boolean> {
  try {
    await fs.promises.access(filePath, fs.constants.F_OK);
    return true;
  } catch {
    return false;
  }
}

export async function isDirectory(filePath: string): Promise<boolean> {
  try {
    const stat = await fs.promises.stat(filePath);
    return stat.isDirectory();
  } catch {
    return false;
  }
}

export async function ensureDir(dirPath: string): Promise<void> {
  try {
    await fs.promises.mkdir(dirPath, { recursive: true });
  } catch (error) {
    throw new ProjectEngineError(
      `Failed to create directory: ${dirPath}`,
      "WORKSPACE_CREATE_FAILED",
      { path: dirPath, originalError: String(error) }
    );
  }
}

export async function readJsonFile(filePath: string): Promise<unknown> {
  try {
    const content = await fs.promises.readFile(filePath, "utf-8");
    return JSON.parse(content);
  } catch (error) {
    if (error instanceof SyntaxError) {
      throw new ProjectEngineError(
        `Invalid JSON in ${path.basename(filePath)}: ${error.message}`,
        "MANIFEST_INVALID_JSON",
        { path: filePath }
      );
    }
    throw new ProjectEngineError(
      `Failed to read file: ${filePath}`,
      "PROJECT_OPEN_FAILED",
      { path: filePath, originalError: String(error) }
    );
  }
}

export async function writeJsonFile(
  filePath: string,
  data: unknown
): Promise<void> {
  try {
    const json = JSON.stringify(data, null, 2);
    await fs.promises.writeFile(filePath, json, "utf-8");
  } catch (error) {
    throw new ProjectEngineError(
      `Failed to write file: ${filePath}`,
      "PROJECT_SAVE_FAILED",
      { path: filePath, originalError: String(error) }
    );
  }
}

export async function safeWriteJsonFile(
  filePath: string,
  data: unknown
): Promise<void> {
  try {
    const json = JSON.stringify(data, null, 2);
    const tempPath = `${filePath}.tmp`;

    await fs.promises.writeFile(tempPath, json, "utf-8");

    try {
      await fs.promises.rename(tempPath, filePath);
    } catch {
      await fs.promises.unlink(tempPath).catch(() => {});
      throw new Error("Failed to rename temporary file");
    }
  } catch (error) {
    throw new ProjectEngineError(
      `Failed to save file: ${filePath}`,
      "PROJECT_SAVE_FAILED",
      { path: filePath, originalError: String(error) }
    );
  }
}
