---
id: mock-and-fixture-policy
title: Mock and Fixture Policy
sidebar_label: Mock & Fixture Policy
---

# Mock and Fixture Policy

NexusSim is a production-grade desktop IDE. This document defines what mocks are allowed, where they live, and what is forbidden in product builds.

---

## The Rule

> No production UI path may render mock/demo/fake data as real project state.

See also: `docs/developer/mock-and-fixture-policy.md` in the repository for the authoritative version.

---

## Allowed

### Developer mock mode

`daemonMocks.ts` is the approved mock module for UI development without a running daemon.

**Activation:** Create `apps/desktop/.env.development.local` (gitignored):
```
VITE_MOCK_DAEMON=true
```

**Gate:** `isMockMode()` in `daemonClient.ts` — reads the env var.

**Audit flag:** Every mock result has `mockData: true` in the result envelope.

### Test fixtures

Test fixtures in `__tests__/fixtures/` or Vitest files never ship in product builds.

### Example projects

`examples/` contains real NexusSim project data for tutorials.

---

## Forbidden

### Mock data in product hooks

```typescript
// FORBIDDEN in production hooks
const MOCK_COMPONENTS = [...]
export function useComponentLibrary() {
  return { components: MOCK_COMPONENTS }
}
```

### Silent fallback on daemon failure

```typescript
// FORBIDDEN
if (!res.success) {
  setComponents(MOCK_COMPONENTS) // hides the real error
}

// REQUIRED
if (!res.success) {
  setError(res.errors[0]?.message ?? 'Component registry unavailable.')
}
```

### VITE_MOCK_DAEMON=true in committed .env files

The committed `apps/desktop/.env` must always have `VITE_MOCK_DAEMON=false`.

---

## How to Run in Mock Mode (Development)

1. Create `apps/desktop/.env.development.local`:
   ```
   VITE_MOCK_DAEMON=true
   ```
2. Run: `npm run -w apps/desktop dev`
3. All daemon commands return mock data from `daemonMocks.ts`.

---

## Verifying Product Build Has No Mocks

```bash
# Verify .env has VITE_MOCK_DAEMON=false
cat apps/desktop/.env

# Build
npm run -w apps/desktop build

# Vite replaces VITE_MOCK_DAEMON at build time. In the output,
# isMockMode() compiles to a comparison against "false" — always returns false.
# Mock code paths become dead code eligible for tree-shaking.
```

---

## Adding a New Daemon Command

1. Add the command to `daemonCommands.ts` with `isMockMode()` guard.
2. Add a mock function to `daemonMocks.ts`.
3. Once daemon supports `--json`, add to `JSON_NATIVE_COMMANDS` in `daemonClient.ts`.

See [Adding a Daemon JSON Command](/developer/adding-daemon-json-command) for the full guide.
