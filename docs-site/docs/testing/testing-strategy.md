---
id: testing-strategy
title: Testing Strategy
---

# Testing Strategy

NexusSim has three testing layers: C++ daemon tests, TypeScript unit tests, and integration/smoke tests.

---

## C++ Daemon Tests (GoogleTest / CTest)

Location: `daemon/tests/`

What to test:
- Every engine (ProjectEngine, ElectricalEngine, PhysicalEngine, etc.)
- Every JSON-native command output shape
- Validation rules (each rule has an expected trigger + non-trigger case)
- Error messages and codes
- Path traversal rejection in file operations
- Import/export round-trip

Run:
```bash
cmake --build daemon/build --parallel 4
ctest --test-dir daemon/build --output-on-failure
```

**Rule**: No new engine is complete without passing C++ tests.

---

## TypeScript Unit Tests (Vitest)

Location: `apps/desktop/src/__tests__/`

What to test:
- Zustand store state transitions (project-store, ui-store)
- Wizard validation logic (canAdvance, validatePackageId)
- Daemon adapter mock-mode output shapes
- Panel state machines (no project / loading / data / error)
- `tauriNative.ts` when Tauri is unavailable (returns null gracefully)

Run:
```bash
npm run -w apps/desktop test
```

---

## Schema Tests

Location: `packages/schema/`

What to test:
- `nexus.project.json` validates valid manifests
- `nexus.project.json` rejects invalid manifests (missing fields, wrong types)
- Component definitions validate correctly
- Diagnostic contracts match expected shape

Run:
```bash
npm run -w packages/schema test
```

---

## Smoke Tests / UI Tests

The smoke checklist (`docs/ui/ui-smoke-checklist.md`) documents manual steps:

1. App starts without crash
2. IDE shell visible immediately (no launcher)
3. Project Explorer shows "No project open"
4. Daemon status shows in status bar (real or unavailable)
5. New Project wizard opens without crash
6. Wizard Cancel returns safely
7. Wizard Create with valid path creates real project
8. Project Explorer updates after creation
9. Open Project with folder picker opens real project
10. Problems Panel shows real diagnostics count

---

## Alpha Testing Checklist

Before alpha release, verify:

- [ ] All C++ tests pass (currently 18/18)
- [ ] TypeScript typecheck passes clean
- [ ] App launches in `tauri:dev` mode
- [ ] Empty IDE state loads without project
- [ ] New Project creates real workspace via daemon
- [ ] Open Project opens via folder picker
- [ ] No `MOCK_RECENT`, `MOCK_TOOLCHAINS`, or `MOCK_COMPONENTS` in production paths
- [ ] Docusaurus docs build without errors
- [ ] Daemon `--health` responds in < 500ms
- [ ] Problems Panel shows real diagnostics after `validate-all`

---

## What NOT to Test in TypeScript

Do not write TypeScript tests for:
- Electrical validation rules (C++ engine concern)
- Physical layout rules (C++ engine concern)
- Simulation tick logic (C++ engine concern)
- Project file creation (C++ ProjectEngine concern)

TypeScript tests only cover TypeScript: UI state, client wrappers, schema validation, utility functions.
