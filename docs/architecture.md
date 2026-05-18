# NexusSim Architecture Overview

## Core Principle

**Simulation authority lives in the C++ daemon. The React frontend is UI-only.**

## System Architecture

```
Desktop App (React)
    ↓
Tauri Bridge (Rust)
    ↓
C++ Daemon (Simulation Authority)
    ↓
Hardware Graph + Engines
```

## What This Means

- **Frontend:** Project editing, visualization, user interaction
- **Daemon:** Simulation state, electrical validation, thermal analysis, runtime GPIO/PWM
- **Bridge:** Secure IPC between frontend and daemon

## Ten Core Engines

1. **Project Engine** — Project CRUD and manifest management
2. **Code Intelligence Engine** — C/C++/Python diagnostics via clangd/pyright
3. **Code-to-Hardware Inference** — Detecting hardware patterns from code
4. **Hardware Graph Engine** — Component nodes and connections
5. **Electrical / Power Engine** — Voltage/current/power validation
6. **Thermal / Cooling Engine** — Thermal estimation and warnings
7. **Simulation Runtime Engine** — GPIO/PWM/UART/I2C/SPI/CAN simulation
8. **Diagnostics / Problems Engine** — Problem collection and presentation
9. **Toolchain / Build Engine** — Build tool detection and integration
10. **Physical Layout Engine** — Component arrangement and mechanical validation

## Status

**Foundation Only** — No engines implemented yet.

This phase creates the base structure. Engines are implemented in subsequent phases.

## Data Flow

```
User edits project
    ↓
Frontend sends project state to daemon
    ↓
Daemon validates against schema
    ↓
Daemon runs validation rules (engines)
    ↓
Daemon returns problems + state
    ↓
Frontend displays problems
```

## TODO

- [ ] HTTP server in daemon
- [ ] Daemon → Frontend telemetry
- [ ] Project loading/saving
- [ ] All 10 engines (phased)
- [ ] MCP server integration
- [ ] Plugin system
