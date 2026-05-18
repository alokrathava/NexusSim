/**
 * NexusSim Shared Utilities
 *
 * Non-domain-specific utility functions and helpers.
 */

/**
 * Create a unique ID with a given prefix.
 *
 * Format: {prefix}-{uuid-like-string}
 */
export function createId(prefix: string): string {
  const timestamp = Date.now().toString(36);
  const randomStr = Math.random().toString(36).substring(2, 9);
  return `${prefix}-${timestamp}${randomStr}`;
}

/**
 * Helper for exhaustive type checking.
 *
 * Usage: switch(value) { case 'a': ... case 'b': ... default: assertNever(value) }
 */
export function assertNever(value: never): never {
  throw new Error(`Unhandled value: ${value} (this is a bug)`);
}

/**
 * Type guard: check if value is a non-empty string.
 */
export function isNonEmptyString(value: unknown): value is string {
  return typeof value === 'string' && value.length > 0;
}

/**
 * Deep clone an object (JSON-serializable values only).
 */
export function deepClone<T>(obj: T): T {
  return JSON.parse(JSON.stringify(obj));
}
