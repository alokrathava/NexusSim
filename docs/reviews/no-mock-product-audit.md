# NexusSim No-Mock Product Audit

**Date:** 2026-05-21  
**Auditor:** Claude Code  
**Branch:** master  
**Scope:** Full desktop app, daemon adapter, Tauri bridge, docs

---

## Audit Findings

| Area | File(s) | Finding | Classification | Product Risk | Required Action | Status |
|---|---|---|---|---|---|---|
| Environment config | `apps/desktop/.env` | `VITE_MOCK_DAEMON=true` committed — any product build enables full mock mode | **Production mock violation** | **CRITICAL** | Set to `false`; document `.env.development.local` pattern | ✅ Fixed |
| Schematic export buttons | `features/schematic/SchematicEditor.tsx:83` | Button tooltips read `(placeholder)` — visible to users | **Product hardcoded data violation** | Minor | Change to `pending implementation` phrasing | ✅ Fixed |
| Component detail "Add to Project" | `features/component-library/ComponentDetail.tsx:159` | Empty `onClick` with comment `placeholder: add to project via daemon` — button does nothing silently | **Product hardcoded data violation** | Minor | Disable button, show `Pending hardware canvas integration` | ✅ Fixed |
| Daemon mock system | `services/daemon/daemonMocks.ts` | 30+ mock functions covering all daemon commands — component registry, electrical, power, simulation, network, plugins, MCP, import/export | **Development-only fixture — properly gated** | None when `.env` is correct | Keep; document isolation policy | ✅ Acceptable |
| Mock mode gate | `services/daemon/daemonClient.ts:152` | `isMockMode()` reads `VITE_MOCK_DAEMON` env var — clean single gate | **Development-only fixture — properly gated** | None when env is `false` | No change required | ✅ Acceptable |
| Mock result envelope | `services/daemon/daemonErrors.ts:31` | `mockData: true` flag injected in all mock responses — auditable | **Development-only fixture — properly gated** | None | No change required | ✅ Acceptable |
| Component Library hook | `features/component-library/useComponentLibrary.ts` | Calls `listComponents()` → daemon (or mock if VITE_MOCK_DAEMON). No inline mock fallback | Safe — proper daemon wiring | None | None | ✅ Clean |
| MCP Panel hook | `features/mcp/useMcp.ts` | Calls `mcpListTools()` / `mcpListResources()` → daemon. Shows error state on failure | Safe — proper daemon wiring | None | None | ✅ Clean |
| Plugin Manager hook | `features/plugins/usePlugins.ts` | Calls `listPlugins()` → daemon. Shows error state on failure | Safe — proper daemon wiring | None | None | ✅ Clean |
| Git Panel hook | `features/git/useGit.ts` | Calls real Tauri git commands. Shows error state on failure | Safe — real native integration | None | None | ✅ Clean |
| setTimeout (Git commit feedback) | `features/git/useGit.ts:136,139` | 2.5s / 3s delay to clear commit status badge | Acceptable UI feedback delay | None | None | ✅ Acceptable |
| setTimeout (Wiring diagram notification) | `features/wiring-diagram/WiringDiagramEditor.tsx:64` | 4s notification auto-dismiss | Acceptable UI feedback delay | None | None | ✅ Acceptable |
| useDebounce setTimeout | `hooks/useDebounce.ts:12` | Standard input debounce pattern | Safe utility | None | None | ✅ Acceptable |
| GitHub Actions section | `features/git/GitPanel.tsx:217` | Comment `GitHub Actions placeholder` — not visible to users | Dead code comment | None | Acceptable | ✅ Acceptable |
| `simulationLevel: "placeholder"` | `daemonMocks.ts:218,294,308,348` | 4 mock component entries have `placeholder` simulation level — this is a valid level name per schema, not a product string | Safe test fixture | None | None | ✅ Acceptable |
| Recent projects | `stores/project-store.ts` | Starts empty (`recentProjects: []`) — real entries only from user actions | Safe | None | None | ✅ Clean |
| Toolchain detection | `services/tauriNative.ts` | Calls real `detect_toolchains` Tauri command | Safe — real native integration | None | None | ✅ Clean |
| VITE_MOCK_DAEMON error message | `services/daemon/daemonClient.ts:85` | Error message mentions `VITE_MOCK_DAEMON=true` — developer-facing only | Acceptable developer hint | None | None | ✅ Acceptable |
| daemonErrors references mock flag | `services/daemon/daemonErrors.ts:53,61` | Error messages reference mock mode for developer guidance | Acceptable developer hint | None | None | ✅ Acceptable |
| Docusaurus docs | `docs-site/` | Missing user-facing IDE guide, example projects, scenarios, graph/diagram views | Needs documentation update | None | Add docs | ✅ Done (this pass) |

---

## Overall Verdict

**Minor mock product risk** → **No mock product risk** (after fixes applied)

The only critical finding was `VITE_MOCK_DAEMON=true` in the committed `.env` file. This has been fixed. All other mock behavior is properly isolated behind `isMockMode()` and will not activate when `VITE_MOCK_DAEMON=false`.

---

## Alpha Readiness Impact

**Minor** — One critical `.env` fix required (applied). Minor UI copy improvements (applied). No architectural changes needed.

---

## Top 10 Required Fixes Before Internal Alpha

1. ✅ **`apps/desktop/.env`** — Changed `VITE_MOCK_DAEMON=true` → `false`. This is the single most important fix.
2. ✅ **SchematicEditor export buttons** — Removed `(placeholder)` from user-visible button titles.
3. ✅ **ComponentDetail "Add to Project"** — Button now disabled with honest `Pending hardware canvas integration` label.
4. **Component Library daemon JSON** — `list-components --json` not yet JSON-native in daemon; component library still relies on mock in dev mode. Add `list-components` to `JSON_NATIVE_COMMANDS` when daemon supports it.
5. **Plugin Manager daemon JSON** — `list-plugins --json` not yet JSON-native. Same as above.
6. **MCP Panel daemon JSON** — `mcp-list-tools` / `mcp-list-resources` not yet JSON-native. Same pattern.
7. **Firmware targets daemon JSON** — `firmware-targets --json` not yet JSON-native.
8. **Runtime start/tick daemon JSON** — `runtime-start`, `runtime-tick` not JSON-native.
9. **Import/Export daemon JSON** — `export-project`, `import-project` not JSON-native.
10. **`.env.development.local` guidance** — Developers need clear documentation on how to run with mock mode. Covered by `docs/developer/mock-and-fixture-policy.md`.

---

## Safe Test Fixtures (Keep As-Is)

- `services/daemon/daemonMocks.ts` — All 30+ mock functions. Isolated behind `VITE_MOCK_DAEMON=true`. Never activates in product builds with correct `.env`.
- `services/daemon/daemonCommands.ts` — `isMockMode()` guards on all 40+ commands. Correct single-gate pattern.
- `services/daemon/daemonErrors.ts` — `makeSuccessResult()` with `mockData: true` flag. Clean mock auditing.

---

## Remaining Pending Implementation Areas

| Area | Pending Work | Notes |
|---|---|---|
| Hardware canvas add-component | Drag/drop component from library to canvas | Pending hardware graph mutation via daemon |
| Schematic export (PDF/SVG/PNG/BOM) | Export commands not yet in daemon | UI buttons disabled pending daemon support |
| Branch switching in Git Panel | `git checkout` requires conflict/clean-check UI | Display-only for now; safe default |
| Pull/Push in Git Panel | Requires auth integration | Out of scope for local-first alpha |
| `list-components` JSON native | Daemon needs `--json` output for component listing | Currently text output; mock fills gap in dev |
| `list-plugins` JSON native | Same pattern | Same status |
| `mcp-list-tools` JSON native | Same pattern | Same status |
| CI status in Git Panel | Requires GitHub API integration | Shown as `unknown` — honest state |
| Component `simulationLevel: placeholder` | RPi, LiPo, Buck, OLED not yet simulation-functional | Shown correctly in UI with warning color |

---

## Mock Isolation Verification

To verify product build does not use mocks:

```bash
# Verify .env has VITE_MOCK_DAEMON=false
cat apps/desktop/.env | grep VITE_MOCK_DAEMON

# Search for any committed .env.* that enables mock mode
grep -r "VITE_MOCK_DAEMON=true" apps/desktop/ --include="*.env*"

# Build and search output for mock mode activation
npm run -w apps/desktop build
# Then grep built output:
grep -r "VITE_MOCK_DAEMON" apps/desktop/dist/
```

---

## Audit Sign-Off

- [x] No production UI path shows mock data when `VITE_MOCK_DAEMON=false`
- [x] No inline mock fallback on daemon failure (hooks show error state)
- [x] No hardcoded recent projects in product paths
- [x] No hardcoded toolchain status (real `detect_toolchains` Tauri command)
- [x] No fake component library data in product paths (daemon-backed, error state on failure)
- [x] No fake Git panel data (real Tauri git commands)
- [x] No fake MCP panel data in product paths (daemon-backed, error state on failure)
- [x] No fake plugin data in product paths (daemon-backed, error state on failure)
- [x] Mock system properly documented in `docs/developer/mock-and-fixture-policy.md`
