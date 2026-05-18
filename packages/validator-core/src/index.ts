/**
 * NexusSim Validator Core
 *
 * Provides validation rule execution and diagnostics aggregation.
 * Individual engine logic (electrical, thermal, physical layout, etc.)
 * is implemented in separate modules, not here.
 */

export type { ValidationContext, ValidationRule, ValidationResult } from './types';

import type { Problem } from '@nexussim/schema';
import type { ValidationContext, ValidationRule, ValidationResult } from './types';

/**
 * Execute validation rules and aggregate problems.
 *
 * This function:
 * - Executes each enabled rule safely
 * - Catches rule errors and returns diagnostics for failures
 * - Aggregates all problems with counts by severity
 * - Returns a comprehensive validation result
 */
export function runValidationRules(
  context: ValidationContext,
  rules: ValidationRule[]
): ValidationResult {
  const problems: Problem[] = [];
  const executedRuleIds: string[] = [];
  let errorCount = 0;
  let warningCount = 0;
  let infoCount = 0;
  let hintCount = 0;

  for (const rule of rules) {
    if (!rule.enabled) {
      continue;
    }

    try {
      const ruleProblems = rule.validate(context);
      problems.push(...ruleProblems);
      executedRuleIds.push(rule.id);

      for (const problem of ruleProblems) {
        switch (problem.severity) {
          case 'error':
            errorCount++;
            break;
          case 'warning':
            warningCount++;
            break;
          case 'info':
            infoCount++;
            break;
          case 'hint':
            hintCount++;
            break;
        }
      }
    } catch (error) {
      problems.push({
        id: `${rule.id}-error-${Date.now()}`,
        severity: 'error',
        category: 'simulation',
        message: `Validation rule "${rule.name}" failed unexpectedly`,
        reason: `Rule error: ${error instanceof Error ? error.message : String(error)}`,
        suggestedFix: 'Check rule implementation and rule parameters',
        ruleId: rule.id,
        context: {
          originalError: error instanceof Error ? error.message : String(error),
        },
      });
      errorCount++;
    }
  }

  return {
    problems,
    ruleIds: executedRuleIds,
    errorCount,
    warningCount,
    infoCount,
    hintCount,
  };
}
