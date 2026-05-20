# NexusSim UI Smoke Checklist

Manual smoke-test checklist for the NexusSim desktop IDE. Run this after every
significant UI change to confirm the golden path still works.

---

## Prerequisites

- `VITE_MOCK_DAEMON=true` in `.env` (or daemon running on `127.0.0.1:7878`)
- `npm run -w apps/desktop dev` running
- Browser at `http://localhost:5173`

---

## 1. App Launch

- [ ] App opens without a JavaScript console error.
- [ ] Welcome screen renders (not the IDE shell).
- [ ] NexusSim branding and version visible.
- [ ] Recent projects list renders (may be empty or show mock projects).

---

## 2. Daemon Status (Welcome Screen)

- [ ] Engine stack section shows daemon status within 2 seconds.
- [ ] In mock mode: status shows "Daemon Ready" or similar.
- [ ] Toolchain section shows at least one toolchain entry.

---

## 3. New Project Wizard

- [ ] "New Project" button opens the wizard overlay.
- [ ] All 6 steps are navigable (Back / Continue).
- [ ] Step 1: Template list renders with at least 3 templates.
- [ ] Step 2: Project name and path fields accept input.
- [ ] Step 3: Hardware component toggles render.
- [ ] Step 4: Firmware framework selector renders.
- [ ] Step 5: Toolchain check renders (mock or live).
- [ ] Step 6: Summary shows all selected values.
- [ ] Dismiss (X) closes the wizard without side effects.

---

## 4. Opening a Project

- [ ] Clicking a recent project card opens the IDE shell.
- [ ] IDE shell renders without a JavaScript console error.
- [ ] MenuBar, Toolbar, ActivityBar, LeftPanel, EditorArea, BottomPanel, StatusBar all visible.

---

## 5. Status Bar (IDE Shell)

- [ ] Daemon status shows (checking → ready/degraded/unavailable).
- [ ] Engine count shows (e.g. "16/16 Engines") once health check resolves.
- [ ] Active project name shows in the status bar.
- [ ] Error count and warning count render (may be 0).
- [ ] Runtime status shows "Idle" by default.
- [ ] Clicking error/warning count opens the Problems bottom panel.

---

## 6. Toolbar

- [ ] "Validate All" button is enabled when a project is open and daemon is available.
- [ ] Clicking "Validate All" shows a spinner, then updates Problems panel.
- [ ] "Run Simulation" button is enabled when a project is open.
- [ ] Clicking "Run Simulation" changes status bar to "Simulating".
- [ ] "Stop" button becomes enabled after simulation starts.
- [ ] Clicking "Stop" changes status bar back to "Stopped".

---

## 7. Activity Bar

- [ ] All 9 top activity items render with icons.
- [ ] Clicking an activity item opens the left panel for that activity.
- [ ] Clicking the same active item toggles the left panel closed/open.
- [ ] Settings icon at the bottom opens the Settings dialog.
- [ ] Problems badge appears and shows count when diagnostics are non-zero.

---

## 8. Left Panel — Project Explorer

- [ ] Project tree renders with at least a root node.
- [ ] Context menu appears on right-click.
- [ ] Panel header is visible.

---

## 9. Left Panel — Component Library

- [ ] Component list renders (mock: ~25 components).
- [ ] Search input filters the list.
- [ ] Category filter tabs work.
- [ ] Clicking a component shows its detail view.

---

## 10. Left Panel — Problems

- [ ] ProblemsPanel renders with filter bar.
- [ ] Problems list shows (may be empty "No problems" state).
- [ ] Filter tabs (All / Errors / Warnings / Info / Hints) respond to clicks.
- [ ] Search input filters problems.
- [ ] Reload button shows spinner then refreshes.

---

## 11. Editor Tabs

- [ ] Hardware Topology tab renders the SVG canvas with nodes.
- [ ] Wiring Diagram tab renders the net table.
- [ ] Physical Layout tab renders the 2D layer view.
- [ ] Firmware tab renders the code editor with mock source.
- [ ] Runtime Simulation tab renders component cards and controls.
- [ ] Closing a tab removes it from the tab bar.
- [ ] Opening a closed tab via the overflow menu adds it back.

---

## 12. Problems Panel (Bottom)

- [ ] Problems bottom panel opens via status bar click.
- [ ] Problems list matches the activity-bar Problems panel (same data hook).
- [ ] Panel can be closed with the X button.

---

## 13. Settings Dialog

- [ ] Settings dialog opens from the activity bar settings icon.
- [ ] At least one settings section renders (General, Appearance, etc.).
- [ ] Dialog closes with Escape or the close button.

---

## 14. Daemon Unavailable State

- [ ] Disable mock mode (`VITE_MOCK_DAEMON` unset, daemon not running).
- [ ] Status bar shows "Daemon Offline" in red.
- [ ] Toolbar "Validate All" and "Run Simulation" buttons are disabled.
- [ ] Hardware Topology canvas shows an error state or "daemon unavailable" message.
- [ ] Problems panel shows empty state (not a crash).

---

## Known Acceptable Gaps (MVP)

- Inspector panel is a placeholder — no content expected.
- Build, Runtime Events, Terminal tabs show placeholder text — expected.
- Physical Layout canvas uses mock data — validation markers may not be accurate.
- Schematic canvas uses mock IC symbols — not connected to live schematic data.
- Daemon Logs tab shows hardcoded example lines — expected.
