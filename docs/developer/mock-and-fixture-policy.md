# Mock and Fixture Policy

NexusSim is a production-grade desktop IDE. This document defines what mocks are allowed, where they can live, and what is forbidden in product builds.

---

## The Rule

> No production UI path may render mock/demo/fake data as real project state.

Product builds must show one of:

| State | When to show |
|---|---|
| `no-project` | No project open |
| `loading` | Data loading |
| `real-data` | Real daemon or file data |
| `empty-real` | Real but empty project (newly created) |
| `pending-json` | Daemon command not yet JSON-native |
| `error` | Typed error state with message |

**Not allowed in product paths:**

| State | Forbidden because |
|---|---|
| `mock-as-real` | Mock data shown as if it were real project data |
| `silent-fallback` | Daemon failure silently replaced with hardcoded data |

---

## What Mocks Are Allowed

### Allowed: Developer mock mode

`daemonMocks.ts` is the single, approved mock module for UI development without a running daemon.

- Location: `apps/desktop/src/services/daemon/daemonMocks.ts`
- Activation: `VITE_MOCK_DAEMON=true` in `.env.development.local` (gitignored)
- Gate: `isMockMode()` in `daemonClient.ts`
- Audit flag: `mockData: true` injected in every mock result envelope

This mock system is intentional, well-architected, and safe. It allows frontend development without a compiled daemon.

### Allowed: Test fixtures

Test fixtures inside `__tests__/fixtures/` or Vitest `*.test.ts` files may use any mock data. These never ship in product builds.

### Allowed: Example project files

`examples/` contains real NexusSim project files used for tutorials. These are not mocks; they are real project data.

---

## What Mocks Are Forbidden

### Forbidden: Mock data in product UI hooks

Hooks in `apps/desktop/src/features/` must not contain hardcoded `MOCK_*` arrays.

Bad:
```typescript
// FORBIDDEN in production hooks
const MOCK_COMPONENTS = [{ id: 'esp32', ... }]
export function useComponentLibrary() {
  return { components: MOCK_COMPONENTS }
}
```

Good:
```typescript
export function useComponentLibrary() {
  const [error, setError] = useState<string | null>(null)
  useEffect(() => {
    listComponents().then((res) => {
      if (!res.success) setError(res.errors[0]?.message ?? 'Failed.')
    })
  }, [])
}
```

### Forbidden: Silent fallback on daemon failure

Bad:
```typescript
if (!res.success) {
  setComponents(MOCK_COMPONENTS) // FORBIDDEN — hides the real error
}
```

Good:
```typescript
if (!res.success) {
  setError(res.errors[0]?.message ?? 'Component registry unavailable.')
}
```

### Forbidden: `VITE_MOCK_DAEMON=true` in committed `.env` files

The committed `apps/desktop/.env` must always have:

```
VITE_MOCK_DAEMON=false
```

---

## Where Mocks Can Live

```
apps/desktop/src/services/daemon/daemonMocks.ts  ← approved, gated
apps/desktop/src/__tests__/fixtures/             ← test-only
apps/desktop/.env.development.local              ← gitignored, local dev only
```

---

## How to Run Development Fixtures

To develop the UI without a running daemon:

1. Create `apps/desktop/.env.development.local` (gitignored):

```
VITE_MOCK_DAEMON=true
```

2. Run the dev server:

```bash
npm run -w apps/desktop dev
```

All daemon commands will return mock data from `daemonMocks.ts`. Mock results have `mockData: true` in their envelope so they can be identified in the browser console.

3. To verify you are in mock mode, open the browser console and look for `mockData: true` in command results.

---

## How to Verify Product Build Does Not Use Mocks

```bash
# 1. Verify committed .env has VITE_MOCK_DAEMON=false
cat apps/desktop/.env

# 2. Verify no committed .env.* enables mock mode
# (only .env.development.local is gitignored and developer-local)
grep -r "VITE_MOCK_DAEMON=true" apps/desktop/ --include=".env*"

# 3. Build and verify no mock references in built output
npm run -w apps/desktop build
grep -r "VITE_MOCK_DAEMON" apps/desktop/dist/ 2>/dev/null && echo "Found" || echo "Clean"
```

Vite replaces `import.meta.env.VITE_MOCK_DAEMON` at build time with the literal string from `.env`. A production build with `VITE_MOCK_DAEMON=false` will compile `isMockMode()` to a comparison against `"false"`, which always returns `false`. The mock code paths become dead code eligible for tree-shaking.

---

## Adding a New Daemon Command

When adding a new daemon command:

1. Add the command implementation to `daemonCommands.ts` with an `isMockMode()` guard.
2. Add a mock function to `daemonMocks.ts` that returns plausible empty/example data.
3. Once the daemon supports `--json` output, add the command to `JSON_NATIVE_COMMANDS` in `daemonClient.ts`.
4. Remove the mock function or keep it clearly behind the `isMockMode()` gate.

See `docs-site/docs/developer/adding-daemon-json-command.md` for step-by-step instructions.

---

## Mock Data vs. Empty State

A mock is data that looks like real project data but isn't tied to a real workspace.

An empty state is honest UI that says "nothing here yet."

| Pattern | Is it a mock? | Allowed? |
|---|---|---|
| `components: []` with "No components" message | No — it's empty state | ✅ Yes |
| `components: [{ id: 'esp32', ... }]` hardcoded | Yes — it's mock data | ❌ No in product |
| Error message: "Component registry unavailable" | No — it's an error state | ✅ Yes |
| `components: MOCK_COMPONENTS` from `daemonMocks.ts` behind `isMockMode()` | Yes — but gated | ✅ Yes in dev mode only |

---

## Audit Trail

- Initial audit: `docs/reviews/no-mock-product-audit.md`
- Mock retirement progress: `docs/ui/mock-retirement-plan.md`
