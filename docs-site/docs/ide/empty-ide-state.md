---
id: empty-ide-state
title: Empty IDE State
---

# Empty IDE State (No Project Open)

When NexusSim starts without a project, the IDE shell is fully visible but the central editor area shows the **Empty IDE State** — an IntelliJ-style welcome panel.

---

## What You See

```
┌─ MenuBar ───────────────────────────────────────────────────────┐
├─ Toolbar ───────────────────────────────────────────────────────┤
│ ┌─ ActivityBar ─┐ ┌─ Left Panel ──────────────────────────────┐ │
│ │               │ │ Project Explorer: No project open          │ │
│ │               │ └────────────────────────────────────────────┘ │
│ │               │ ┌─ Editor Area ─────────────────────────────┐ │
│ │               │ │  ┌─ Start ──────┐ ┌─ Recent Projects ──┐ │ │
│ │               │ │  │ New Project  │ │  (empty or list)   │ │ │
│ │               │ │  │ Open Project │ │                    │ │ │
│ │               │ │  │ Import .nxs  │ └────────────────────┘ │ │
│ │               │ │  └─────────────┘ ┌─ Engine Status ─────┐ │ │
│ │               │ │                  │ Daemon: Ready        │ │ │
│ │               │ │                  │ Toolchains: real     │ │ │
│ │               │ │                  └────────────────────────┘ │ │
│ │               │ └───────────────────────────────────────────┘ │
│ └───────────────┘                                               │
├─ StatusBar ─────────────────────────────────────────────────────┤
```

---

## Actions

| Action | Behavior |
|---|---|
| **New Project** | Opens the 6-step New Project Wizard |
| **Open Project** | Tauri native folder picker → daemon `open-project` |
| **Import .nxs** | Import a `.nxs` archive (coming soon) |
| **Clone from GitHub** | Not yet implemented |
| **Toolchain Manager** | Navigate to Settings > Toolchains |
| **Settings** | Open the Settings dialog |

---

## Recent Projects

Recent projects are stored in the `useProjectStore` Zustand store. They are populated by real project opens — no fake data is pre-loaded.

Initially the list is empty. After opening projects they appear here with:
- Project name and path
- Last opened timestamp
- Error / warning count from last validation

---

## Engine Status (Right Panel)

Shows live data from `useDaemonStatus()`:
- **Daemon** — health from `--health --json`
- **C++ Engines** — ready count from `--engines --json`
- **Toolchains** — detected via `detect_toolchains` Tauri command (real system detection)

If Tauri is not available (browser dev), the toolchain section shows: _"Toolchain detection requires the NexusSim desktop app."_

---

## No Separate Launcher

NexusSim does **not** show a pre-project splash or launcher screen. The full IDE shell is always visible. This matches the IntelliJ/Android Studio model where:

- The menu bar is always accessible
- The activity bar is always clickable
- The status bar always shows system health
- Settings and Toolchain Manager are reachable without a project
