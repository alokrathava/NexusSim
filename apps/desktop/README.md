# NexusSim Desktop IDE

The main NexusSim user interface built with Tauri, React, and TypeScript.

## Status

**Placeholder - Not Yet Implemented**

This directory is reserved for the desktop application. Do not create a full Tauri app yet to avoid conflicting with future initialization.

## Planned Tech Stack

- **Framework:** Tauri 2.x
- **UI Library:** React 18+
- **Styling:** Tailwind CSS
- **Components:** shadcn/ui
- **State:** Zustand or Redux Toolkit
- **Build:** Vite
- **Editor:** Monaco Editor (VS Code editor)
- **Graph Visualization:** React Flow or custom SVG/Canvas
- **Language:** TypeScript (strict mode)

## Planned Features

### Core UI

- [ ] Project Explorer
- [ ] Hardware Canvas (drag-drop component design)
- [ ] Electrical Schematic View
- [ ] Physical Layout View (2D top/side)
- [ ] Virtual Control Board (GPIO/PWM/sensor inputs)
- [ ] Problems Panel
- [ ] Serial Monitor
- [ ] Telemetry Console
- [ ] Command Palette
- [ ] Settings Panel

### Project Management

- [ ] Create new project
- [ ] Open recent projects
- [ ] Save/autosave
- [ ] Project settings
- [ ] Export BOM (Bill of Materials)
- [ ] Export project archive

### Hardware Design

- [ ] Component library sidebar
- [ ] Drag-drop components onto canvas
- [ ] Draw connections/wires
- [ ] Pin assignment UI
- [ ] Component configuration panel
- [ ] Real-time problem feedback

### Physical Layout

- [ ] 2D zone visualization
- [ ] Component placement drag-drop
- [ ] Rotation and scaling
- [ ] Constraint visualization
- [ ] COG indicator
- [ ] Thermal heatmap

### Simulation

- [ ] Start/pause/stop simulation
- [ ] GPIO/PWM value adjustment sliders
- [ ] Sensor value injection
- [ ] Live GPIO state display
- [ ] Servo angle visualization
- [ ] Motor speed visualization
- [ ] Serial output terminal

### Code Integration

- [ ] Code editor for C/C++/Python
- [ ] Syntax highlighting via Monaco
- [ ] Diagnostics inline (clangd/pyright)
- [ ] Build output
- [ ] Error/warning tracking

## Architecture

```
apps/desktop/src/
├── app/                         # App shell and main layout
├── components/                  # UI components
│   ├── common/                  # Shared UI widgets
│   ├── project-explorer/        # Project explorer panel
│   ├── hardware-canvas/         # Component design canvas
│   ├── physical-layout/         # 2D layout view
│   ├── problems-panel/          # Diagnostics display
│   ├── simulation-controls/     # Simulation UI
│   └── code-editor/             # Code editor
├── features/                    # Feature modules
│   ├── project/                 # Project CRUD
│   ├── hardware-graph/          # Hardware graph state
│   ├── physical-layout/         # Physical layout state
│   ├── simulation/              # Simulation state
│   ├── problems/                # Problems aggregation
│   └── toolchain/               # Toolchain detection
├── services/                    # External service integration
│   ├── daemon-api.ts            # Daemon HTTP client
│   ├── project-api.ts           # Project file operations
│   └── telemetry.ts             # Telemetry WebSocket
├── stores/                      # Zustand stores
│   ├── project-store.ts
│   ├── hardware-graph-store.ts
│   ├── physical-layout-store.ts
│   ├── problems-store.ts
│   ├── simulation-store.ts
│   └── ui-store.ts
├── hooks/                       # Custom React hooks
├── types/                       # TypeScript types
├── styles/                      # Global styles
└── main.tsx                     # Entry point
```

## Getting Started (When Ready)

```bash
# Initialize Tauri app (when ready)
npm create tauri-app

# Install dependencies
npm install

# Run dev server
npm run dev

# Build for production
npm run build
```

## Key Design Principles

1. **Synchronous Project Editing** — React state mirrors project file
2. **Async Hardware Validation** — Daemon validates in background
3. **Real-Time Problems** — Problems update as user edits
4. **Responsive Canvas** — Hardware canvas should be smooth
5. **Clear Error Messages** — Problems must be actionable
6. **Simulation Authority in Daemon** — Never simulate in React

## TODO

- [ ] Tauri initialization
- [ ] React + TypeScript setup
- [ ] Zustand store setup
- [ ] Tailwind + shadcn/ui integration
- [ ] Monaco Editor integration
- [ ] React Flow or custom canvas
- [ ] Daemon communication layer
- [ ] Core UI layout
- [ ] Project Explorer
- [ ] Hardware Canvas MVP
- [ ] Problems Panel
- [ ] Simulation Controls
- [ ] Physical Layout View
- [ ] Code Editor
