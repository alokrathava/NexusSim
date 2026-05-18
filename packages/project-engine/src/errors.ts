/**
 * NexusSim Project Engine Error Types
 */

export type ProjectEngineErrorCode =
  | "INVALID_PROJECT_NAME"
  | "INVALID_PROJECT_DIRECTORY"
  | "PROJECT_ALREADY_EXISTS"
  | "PROJECT_NOT_FOUND"
  | "MANIFEST_NOT_FOUND"
  | "MANIFEST_INVALID_JSON"
  | "MANIFEST_VALIDATION_FAILED"
  | "WORKSPACE_CREATE_FAILED"
  | "PROJECT_SAVE_FAILED"
  | "PROJECT_OPEN_FAILED";

export class ProjectEngineError extends Error {
  constructor(
    message: string,
    public readonly code: ProjectEngineErrorCode,
    public readonly details?: Record<string, unknown>
  ) {
    super(message);
    this.name = "ProjectEngineError";
    Object.setPrototypeOf(this, ProjectEngineError.prototype);
  }
}
