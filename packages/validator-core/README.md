# @nexussim/validator-core

Validation rule execution and diagnostics aggregation for NexusSim.

## Purpose

This package provides:

1. **Types** for validation rules and contexts
2. **Rule Executor** that runs rules safely and aggregates problems
3. **Foundation** for engine-specific validation logic

## Usage

### Implementing a Validation Rule

```typescript
import type { ValidationRule } from '@nexussim/validator-core';

const exampleRule: ValidationRule = {
  id: 'electrical.missing-ground',
  name: 'Missing Ground Connection',
  description: 'Checks for missing ground connections',
  enabled: true,
  validate(context) {
    const problems = [];
    // TODO: Implement actual validation logic
    return problems;
  },
};
```

### Running Validation

```typescript
import { runValidationRules } from '@nexussim/validator-core';

const result = runValidationRules(context, [exampleRule]);

console.log(`Found ${result.errorCount} errors`);
console.log(`Found ${result.warningCount} warnings`);
for (const problem of result.problems) {
  console.log(`[${problem.severity}] ${problem.message}`);
}
```

## Architecture

Individual validation logic (electrical rules, thermal rules, physical layout rules, etc.) is **not** implemented here. Instead:

- Electrical validation rules are in `packages/validator-core/src/rules/electrical/` (future)
- Thermal rules are in `packages/validator-core/src/rules/thermal/` (future)
- Physical layout rules are in `packages/validator-core/src/rules/physical/` (future)
- Code validation rules are in `packages/validator-core/src/rules/code/` (future)

Each rule module exports a list of rules for that domain.

## Rule Execution

`runValidationRules()` ensures:

- Rules are executed safely (errors are caught)
- Rule failures produce diagnostic problems
- All problems are counted and categorized
- Result includes list of executed rule IDs

## Status

- [x] Types and interfaces
- [x] Rule executor
- [ ] TODO(nexussim-mvp): Electrical validation rules
- [ ] TODO(nexussim-mvp): Physical layout validation rules
- [ ] TODO(nexussim-mvp): Thermal validation rules
- [ ] TODO(nexussim-mvp): Hardware graph validation rules
- [ ] TODO(nexussim-mvp): Code-to-hardware inference rules
