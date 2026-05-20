# NexusSim Desktop IDE

The NexusSim desktop IDE shell — built with React, TypeScript, Vite, and Tailwind CSS.

## Status

**IDE Shell Implemented** — Task 1 complete.

## Tech Stack

- **Framework:** Vite + React 18
- **Language:** TypeScript (strict)
- **Styling:** Tailwind CSS with NexusSim design tokens
- **State:** Zustand
- **Icons:** lucide-react
- **Future:** Tauri 2.x desktop wrapper

## Development

```bash
# From monorepo root
npm run dev                     # starts Vite dev server at http://localhost:1420

# Or from this directory
npm run dev
npm run build
npm run typecheck
```

## Implemented (Task 1)

- [x] Dark IDE theme — design tokens as CSS variables + Tailwind config
- [x] IDE shell layout — menu bar, toolbar, activity bar, panels, status bar
- [x] MenuBar — File/Edit/View/Navigate/Run/Tools/Git/Window/Help menus
- [x] Toolbar — project, validate, simulate, target selector, git branch
- [x] ActivityBar — 10 activity items with active indicator and badge support
- [x] LeftPanel — Project Explorer (tree) and Component Library with search
- [x] EditorArea — tabbed editor with 9 placeholder canvas views
- [x] InspectorPanel — collapsible sections, property rows
- [x] BottomPanel — Problems, Build, Terminal, Runtime Events, Daemon Logs, Git
- [x] StatusBar — daemon status, engine count, git branch, error/warning counts
- [x] Zustand UI store — panel open/close, active tabs, activity state
- [x] Sample problems, tree structure, daemon log placeholder content

## Architecture

```
src/
├── app/
│   └── IDEShell.tsx            # Root IDE layout shell
├── components/
│   └── layout/
│       ├── MenuBar.tsx
│       ├── Toolbar.tsx
│       ├── ActivityBar.tsx
│       ├── LeftPanel.tsx
│       ├── EditorArea.tsx
│       ├── InspectorPanel.tsx
│       ├── BottomPanel.tsx
│       └── StatusBar.tsx
├── stores/
│   └── ui-store.ts             # Zustand UI state
├── styles/
│   └── globals.css             # Design tokens + Tailwind directives
├── types/
│   └── ui.ts                   # UI type definitions
├── App.tsx
└── main.tsx
```

## Next: Task 2 — Daemon Adapter Foundation

Wire the UI shell to the C++ daemon via a typed TypeScript service layer.
