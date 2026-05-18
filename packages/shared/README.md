# @nexussim/shared

Shared utility functions for NexusSim packages.

**Purpose:** Non-domain-specific helpers used across packages.

**Do not:** Add engine logic here (that belongs in validator-core or other domain packages).

## Utilities

### createId(prefix: string): string

Create a unique ID with a prefix.

```typescript
createId('node') // → 'node-abc123xyz'
```

### assertNever(value: never): never

Exhaustive type checking helper. Throws if unreachable code is reached.

```typescript
switch(category) {
  case 'power': return handlePower(p);
  case 'thermal': return handleThermal(t);
  default: assertNever(category); // TS error if category type is extended
}
```

### isNonEmptyString(value: unknown): value is string

Type guard for non-empty strings.

```typescript
if (isNonEmptyString(label)) {
  console.log(label.toUpperCase());
}
```

### deepClone<T>(obj: T): T

Deep clone for JSON-serializable objects.

```typescript
const copy = deepClone(project);
```

## Status

- [x] Basic utilities
- [ ] TODO(nexussim-mvp): More utilities as needed
