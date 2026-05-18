# NexusSim

Local-first, desktop-first, plugin-powered IDE for IoT, robotics, embedded Linux, and cyber-physical systems development.

## What is NexusSim?

NexusSim enables developers to:

- Build hardware-software systems visually
- Add and wire virtual hardware components
- Arrange components physically inside a device layout
- Write and analyze C, C++, and Python code
- Detect code, compiler, wiring, electrical, power, thermal, and physical-layout problems
- Simulate system behavior locally before touching real hardware
- Integrate with PlatformIO, CMake, GCC/Clang, Python, and future embedded toolchains
- Expose safe project context to AI coding agents through a local MCP server

## Core Positioning

> NexusSim is the local-first, plugin-powered IDE for IoT, robotics, embedded Linux, and cyber-physical systems — enabling developers to build, wire, simulate, debug, and validate full hardware-software systems before touching physical hardware.

## Repository Structure

```
nexussim/
├── apps/
│   └── desktop/                    # Tauri + React + TypeScript desktop IDE
├── packages/
│   ├── component-registry/         # Hardware component definitions
│   ├── schema/                     # Shared JSON schemas and types
│   ├── shared/                     # Shared TypeScript utilities
│   ├── validator-core/             # Validation rules and diagnostics
│   └── plugin-sdk/                 # Future plugin SDK
├── daemon/                         # C++ backend simulation daemon
├── plugins/                        # Future official plugins
├── tools/                          # Build scripts and dev tools
├── docs/                           # Project documentation
├── examples/                       # Example NexusSim projects
├── .github/                        # CI/CD workflows
├── .vscode/                        # VS Code settings/tasks
└── CLAUDE.md                       # Developer guidelines
```

## Current Status

This is the **base repository foundation**. Core engines are not yet implemented.

Current foundation includes:
- Root monorepo configuration
- TypeScript package structure
- JSON schemas (project, component, problem, hardware graph, physical layout)
- Component registry with MVP hardware definitions
- C++ daemon skeleton with health check
- Documentation stubs
- Example project template
- VS Code recommended configuration
- GitHub Actions CI/CD workflow

## Getting Started

### Prerequisites

- Node.js 18+
- npm 9+
- CMake 3.20+
- C++20 compiler (GCC, Clang, or MSVC)

### Installation

```bash
# Install all dependencies
npm install

# Build all packages
npm run build

# Build C++ daemon
npm run build:daemon

# Run tests
npm run test
npm run test:daemon
```

### Development

```bash
# Start desktop app (when implemented)
npm run dev

# Type check all packages
npm run typecheck

# Lint all packages
npm run lint

# Format all packages
npm run format

# Validate schemas and components
npm run validate
```

## Architecture

NexusSim is built around 10 core engines:

1. **Project Engine** — Project creation, opening, saving, autosave
2. **Code Intelligence Engine** — Diagnostics for C/C++/Python via clangd, pyright, etc.
3. **Code-to-Hardware Inference Engine** — Predicting hardware usage from code patterns
4. **Hardware Graph Engine** — Managing boards, sensors, actuators, pins, and connections
5. **Electrical / Power Engine** — Voltage/current/power validation and estimation
6. **Thermal / Cooling Engine** — Thermal throttling, cooling requirement validation
7. **Simulation Runtime Engine** — GPIO/PWM/UART/I2C/SPI/CAN runtime in C++ daemon
8. **Diagnostics / Problems Engine** — Collecting and presenting diagnostics
9. **Toolchain / Build Engine** — Detecting and managing build tools
10. **Physical Layout Engine** — Component arrangement and mechanical validation

**Key Principle:** Simulation authority belongs in the C++ daemon, not the React frontend.

## Data Contracts

All data is schema-driven. Schemas are in `packages/schema/schemas/`:

- `project.schema.json` — Project manifest structure
- `component.schema.json` — Hardware component definition
- `hardware-graph.schema.json` — Hardware connections
- `physical-layout.schema.json` — Component arrangement
- `problem.schema.json` — Diagnostic problems

## Development Guidelines

See `CLAUDE.md` for complete development guidelines, including:

- Architecture rules and non-negotiables
- Code style and naming
- TypeScript and C++ standards
- Error handling and logging
- Testing strategy
- Security requirements
- Implementation order

## First Demo Target

The first reference demo will be an **ESP32 Smart Distance Gate**:

- ESP32 DevKit
- HC-SR04 ultrasonic sensor
- SG90 servo
- LED
- Button
- Battery + buck converter

This proves visual design, electrical validation, physical layout checks, and simulation.

## License

(To be determined)

## Contributing

See `CLAUDE.md` for contribution guidelines and architecture overview.
