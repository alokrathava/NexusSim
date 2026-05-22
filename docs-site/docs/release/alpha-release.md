---
id: alpha-release
title: Alpha Release Process
---

# Alpha Release Process

NexusSim is targeting a developer-preview alpha release.

---

## Alpha Definition

Alpha is complete when:
- NexusSim starts as a real IDE (not a demo launcher)
- New Project creates a real C++ project via daemon
- Open Project opens a real workspace folder
- Problems Panel shows real diagnostics from at least 2 engines
- No production UI shows fake/mock data without a clear "Pending" label
- The installer builds and installs on Windows 11
- The app opens on a fresh machine (WebView2 pre-installed)

---

## Release Checklist

### Code Quality
- [ ] `npm run -w apps/desktop typecheck` passes clean
- [ ] `npm run -w apps/desktop lint` passes with 0 warnings
- [ ] `ctest --test-dir daemon/build --output-on-failure` — all tests pass
- [ ] No `console.error` or `console.warn` from core flows

### Mock Retirement
- [ ] `MOCK_RECENT` removed (done)
- [ ] `MOCK_TOOLCHAINS` removed (done)
- [ ] Welcome Screen removed as routing (done)
- [ ] All remaining mocks isolated behind `VITE_MOCK_DAEMON=true`

### Real Flows
- [ ] New Project creates workspace via daemon ✓
- [ ] Open Project uses folder picker + daemon ✓
- [ ] Validate runs `validate-all --json` ✓
- [ ] Toolchain detection via `detect_toolchains` ✓

### Build
- [ ] `npm run -w apps/desktop tauri:build` succeeds
- [ ] Installer tested on clean Windows 11 VM
- [ ] App icon replaced (currently 1×1 placeholder)
- [ ] Bundle version set correctly in `tauri.conf.json`

### Documentation
- [ ] Docusaurus site builds: `npm run docs:build`
- [ ] `docs/architecture/code-mental-map.md` up to date
- [ ] `CLAUDE.md` reflects current architecture

---

## Release Build Commands

```powershell
# Full release build
npm run -w apps/desktop tauri:build

# Output
apps/desktop/src-tauri/target/release/bundle/
  ├── msi/NexusSim_0.1.0_x64_en-US.msi
  └── nsis/NexusSim_0.1.0_x64-setup.exe
```

---

## Known Alpha Limitations

These are documented gaps, not bugs:

| Feature | Status |
|---|---|
| Project Explorer real file tree | ⏳ Pending `read_project_tree` |
| Hardware Topology from real files | ⏳ Pending panel wiring |
| Physical Layout from real files | ⏳ Pending panel wiring |
| Power Analysis JSON-native | ⏳ Pending daemon command upgrade |
| Component Library real data | ⏳ Pending `list-components --json` |
| Import .nxs via file picker | ⏳ Pending |
| Clone from GitHub | ⏳ Not started |
| Cross-platform folder picker | ⏳ Pending `tauri-plugin-dialog` |
| macOS / Linux support | ⏳ Future milestone |

---

## Feedback Collection

During alpha:
- GitHub Issues: https://github.com/nexussim/nexussim/issues
- Tag issues: `alpha`, `bug`, `feature-request`
- Priority: crashes > wrong data > missing features > cosmetic
