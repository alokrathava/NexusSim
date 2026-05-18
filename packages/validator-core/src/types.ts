/**
 * Validation rule types and interfaces.
 */

import type { Problem, ProjectManifest, HardwareGraph, PhysicalLayout } from '@nexussim/schema';

export interface ValidationContext {
  project: ProjectManifest;
  hardwareGraph: HardwareGraph;
  physicalLayout: PhysicalLayout;
  metadata?: Record<string, unknown>;
}

export interface ValidationRule {
  id: string;
  name: string;
  description: string;
  enabled: boolean;
  validate: (context: ValidationContext) => Problem[];
}

export interface ValidationResult {
  problems: Problem[];
  ruleIds: string[];
  errorCount: number;
  warningCount: number;
  infoCount: number;
  hintCount: number;
}
