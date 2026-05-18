# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

---

## Repository Overview

NexusSim is a **local-first, desktop-first, plugin-powered IDE for IoT, robotics, embedded Linux, and cyber-physical systems development**.

NexusSim allows developers to:

- Build hardware-software systems visually.
- Add and wire virtual hardware components.
- Arrange components physically inside a robot/device layout.
- Write and analyze C, C++, and Python code.
- Detect code, compiler, wiring, electrical, power, thermal, cooling, and physical-layout problems.
- Simulate system behavior locally before touching real hardware.
- Integrate with PlatformIO, CMake, GCC/Clang, Python, and future embedded toolchains.
- Expose safe project context to AI coding agents through a local MCP server.

Final product positioning:

> NexusSim is the local-first, plugin-powered IDE for IoT, robotics, embedded Linux, and cyber-physical systems — enabling developers to build, wire, simulate, debug, and validate full hardware-software systems before touching physical hardware.

NexusSim is **not only a circuit simulator**. It is a full **code + hardware + electrical + physical + thermal + simulation IDE**.

---

## Repository Structure

NexusSim is a monorepo containing multiple interconnected components:

```text
nexussim/
├── apps/
│   └── desktop/                    # Tauri + React + TypeScript desktop IDE
│
├── packages/
│   ├── component-registry/         # Hardware component definitions and registry
│   ├── schema/                     # Shared JSON schemas and generated types
│   ├── shared/                     # Shared TypeScript utilities/helpers
│   ├── validator-core/             # Validation rules and diagnostics logic
│   └── plugin-sdk/                 # Future plugin SDK
│
├── daemon/                         # C++ backend simulation daemon
│   ├── src/
│   ├── include/
│   ├── tests/
│   └── CMakeLists.txt
│
├── plugins/                        # Future official plugins
│   ├── esp32/
│   ├── arduino/
│   ├── platformio/
│   └── mqtt/
│
├── tools/                          # Build scripts and development tools
├── docs/                           # Project documentation
├── examples/                       # Example NexusSim projects
├── .github/                        # CI/CD workflows
├── .vscode/                        # Recommended VS Code settings/tasks
├── CLAUDE.md
├── README.md
├── package.json
└── .gitignore
```

---

## Core Product Architecture

The intended architecture is:

```text
NexusSim Desktop IDE
        ↓
Tauri / Rust Native Bridge
        ↓
Local C++ Simulation Daemon
        ↓
Hardware Graph + Electrical + Thermal + Physical + Simulation Engines
```

The frontend must not become the simulation engine.

The C++ daemon owns runtime simulation state. The desktop app owns user interaction, visualization, project editing, and orchestration.

---

## Core Engines

NexusSim should be developed around these engines:

```text
NexusSim Core Engines
├── 1. Project Engine
├── 2. Code Intelligence Engine
├── 3. Code-to-Hardware Inference Engine
├── 4. Hardware Graph Engine
├── 5. Electrical / Power Engine
├── 6. Thermal / Cooling Engine
├── 7. Simulation Runtime Engine
├── 8. Diagnostics / Problems Engine
├── 9. Toolchain / Build Engine
└── 10. Physical Layout / Mechanical Arrangement Engine
```

### 1. Project Engine

Responsible for:

- Creating projects.
- Opening projects.
- Saving projects.
- Autosave.
- Managing `nexus.project.json`.
- Project folder structure.
- Component references.
- Firmware bindings.
- Simulation settings.
- Physical layout state.

### 2. Code Intelligence Engine

Responsible for:

- C diagnostics.
- C++ diagnostics.
- Python diagnostics.
- Syntax errors.
- Type errors.
- Static analysis.
- Missing imports.
- Formatting.
- Go to definition.
- Find references.
- Build diagnostics.

Use existing tools:

- `clangd`
- `clang-tidy`
- `clang-format`
- `pyright` or `basedpyright`
- `ruff`

Do not build a compiler, interpreter, or language server from scratch.

### 3. Code-to-Hardware Inference Engine

Responsible for reading C, C++, and Python code and predicting hardware usage.

It should detect:

- GPIO usage.
- PWM usage.
- UART usage.
- I2C usage.
- SPI usage.
- CAN usage.
- Servo libraries.
- Motor libraries.
- Ultrasonic sensor patterns.
- Python GPIO libraries.
- PlatformIO board configuration.
- Missing hardware components.
- Code-to-wiring mismatch.

Example:

```cpp
servo.attach(13);
```

Expected inference:

```text
Servo motor likely connected to GPIO 13.
Suggest adding a generic servo to the hardware graph.
```

Default behavior must be **suggest-only**, not automatic destructive mutation.

### 4. Hardware Graph Engine

Responsible for:

- Boards.
- Sensors.
- Actuators.
- Pins.
- Wires.
- Power rails.
- Ground.
- Interfaces.
- Component instances.
- Connections.
- Electrical schematic state.
- Topology state.

This is the source of truth for virtual hardware connections.

### 5. Electrical / Power Engine

Responsible for:

- Voltage mismatch detection.
- Current draw estimation.
- Power rail validation.
- Battery capability validation.
- Regulator overload detection.
- Brownout risk.
- Short circuit risk.
- Leakage/backfeeding risk.
- GPIO overcurrent.
- Motor stall current.
- Servo startup current.
- Missing resistors.
- Missing common ground.
- Protection checks.

MVP should use rule-based validation and approximate electrical models, not full SPICE simulation.

### 6. Thermal / Cooling Engine

Responsible for:

- Thermal throttling prediction.
- Regulator heating.
- Motor driver heating.
- SBC heating.
- Battery heating.
- Enclosure airflow.
- Fan requirements.
- Fan current draw.
- Fan PWM control.
- Heatsink presence.
- Ambient temperature.
- Thermal shutdown risk.

### 7. Simulation Runtime Engine

Responsible for:

- Simulation clock.
- GPIO state.
- PWM state.
- UART logs.
- I2C/SPI/CAN behavior.
- Sensor values.
- Motor movement.
- Servo angle.
- LED state.
- Battery drain.
- Fault injection.
- Runtime telemetry.

This engine belongs primarily inside `daemon/`.

### 8. Diagnostics / Problems Engine

Responsible for collecting and presenting diagnostics from all engines.

It should:

- Collect errors, warnings, info, and hints.
- Deduplicate problems.
- Rank severity.
- Attach affected files, code lines, components, pins, wires, and layout zones.
- Provide suggested fixes.
- Offer safe auto-fixes where possible.
- Feed the Problems Panel.

Problem categories include:

```text
code
build
board
pin
wiring
protocol
power
battery
current
thermal
cooling
network
firmware_binding
simulation
physical_layout
safety
manufacturing
```

### 9. Toolchain / Build Engine

Responsible for:

- Detecting C compiler.
- Detecting C++ compiler.
- Detecting Python.
- Detecting PlatformIO.
- Detecting ESP-IDF.
- Detecting Arduino CLI.
- Detecting CMake.
- Detecting Ninja.
- Running builds.
- Parsing compiler errors.
- Managing Python virtual environments.
- Offering managed toolchain installation later.

NexusSim must not require users to manually fix everything before starting. The IDE should show toolchain health clearly.

### 10. Physical Layout / Mechanical Arrangement Engine

Responsible for physical arrangement of components inside a robot, IoT device, or embedded system.

It must support placement of:

- Wheels.
- Motors.
- Battery.
- BMS.
- Motor drivers.
- Power distribution modules.
- MCU boards.
- Expansion boards.
- Linux/SBC boards.
- AI boards.
- Router/Wi-Fi modules.
- Heatsinks.
- Cooling fans.
- Ultrasonic sensors.
- Cameras.
- LiDAR.
- Bumpers.
- IR sensors.
- LEDs.
- Charging ports.
- Debug ports.
- Pogo contacts.
- Service access points.

It must validate:

- Battery low/center placement.
- Wheel/motor alignment.
- Sensor field of view.
- Sensor direction.
- LiDAR/camera obstruction.
- Fan intake/exhaust airflow.
- Thermal clearance.
- Cable routing.
- Service access.
- Antenna blockage.
- High-current wire routing.
- Center of gravity.
- Weight imbalance.
- Moving-part clearance.
- Heat-source proximity to battery.

MVP should start with a **2D layered top/side physical layout**, not 3D.

---

## Development Commands

The monorepo uses npm workspaces.

### Root Commands

```bash
# Install all dependencies from root
npm install

# Start desktop app
npm run dev

# Build desktop app
npm run build

# Run tests across workspace
npm run test

# Lint workspace
npm run lint

# Type-check workspace
npm run typecheck

# Format workspace
npm run format
```

### Workspace-Specific Commands

```bash
# Desktop app
npm run -w apps/desktop dev
npm run -w apps/desktop build
npm run -w apps/desktop test
npm run -w apps/desktop lint

# Schema package
npm run -w packages/schema build
npm run -w packages/schema test

# Validator core
npm run -w packages/validator-core build
npm run -w packages/validator-core test

# Shared package
npm run -w packages/shared build
npm run -w packages/shared test

# Component registry
npm run -w packages/component-registry validate
npm run -w packages/component-registry test
```

### C++ Daemon Commands

```bash
cd daemon

# Configure
cmake -B build

# Build
cmake --build build

# Run tests
ctest --test-dir build

# Or, if test target exists
cmake --build build --target test
```

On Windows, Debug binaries may be inside:

```text
daemon/build/Debug/
```

---

## Architecture Notes

### Monorepo Structure

- `apps/desktop` contains the desktop IDE.
- `packages/schema` is the source of truth for shared data contracts.
- `packages/component-registry` contains hardware component definitions.
- `packages/validator-core` contains validation rules and diagnostic generation.
- `packages/shared` contains non-domain shared utilities.
- `daemon` contains the C++ runtime and simulation authority.
- `docs` contains architecture and implementation documentation.
- `examples` contains sample NexusSim projects.

### Frontend: `apps/desktop`

The desktop app should use:

- Tauri
- React
- TypeScript
- Vite
- Tailwind CSS
- shadcn/ui
- Monaco Editor
- React Flow or custom SVG/canvas layer
- Zustand or Redux Toolkit

The desktop app is responsible for:

- Project Explorer.
- Hardware Canvas.
- Electrical Schematic View.
- Physical Layout View.
- Virtual Control Board.
- Problems Panel.
- Serial Monitor.
- Telemetry Console.
- Command Palette.
- Settings.
- Toolchain Health UI.
- Plugin UI later.

The desktop app must not own simulation authority.

### Native Bridge: Tauri / Rust

The Tauri/Rust layer is responsible for:

- Secure file system access.
- Process management.
- Starting/stopping the C++ daemon.
- Local permissions.
- Toolchain detection helpers.
- Installer/update helpers later.

### Backend: `daemon/`

The C++ daemon is responsible for:

- Runtime hardware graph.
- Simulation clock.
- GPIO/PWM/UART/I2C/SPI/CAN runtime.
- Runtime electrical estimation.
- Runtime thermal estimation.
- Runtime diagnostics.
- Telemetry streaming.
- Local API.

Use:

- C++20 or C++23.
- CMake.
- GoogleTest.
- `nlohmann/json`.
- `spdlog`.
- `cpp-httplib`, Boost.Beast, or equivalent for local HTTP.
- WebSocket library for telemetry.

### Schema: `packages/schema`

The schema package defines shared contracts for:

- `nexus.project.json`.
- Component definitions.
- Hardware graph.
- Physical layout.
- Diagnostics/problems.
- Simulation config.
- Plugin manifests later.

Schemas should be JSON Schema first. TypeScript types may be generated from schemas.

### Validator Core: `packages/validator-core`

The validator core should contain rule logic for:

- Hardware graph validation.
- Electrical validation.
- Power validation.
- Physical layout validation.
- Code-to-hardware validation.
- Thermal/cooling validation later.

Validator outputs must use the shared Problem/Diagnostic schema.

### Component Registry: `packages/component-registry`

The component registry contains hardware component definitions, not React UI components.

It should include components such as:

- ESP32 DevKit.
- Arduino-compatible generic board.
- LED.
- Button.
- Servo.
- DC motor.
- Motor driver.
- HC-SR04 ultrasonic sensor.
- Battery.
- BMS.
- Buck converter.
- Cooling fan.
- Wheel.
- Chassis/base.
- Raspberry Pi/SBC placeholder.
- Expansion board placeholder.

Each component should define:

- ID.
- Name.
- Category.
- Pins.
- Electrical metadata.
- Physical metadata.
- Thermal metadata where applicable.
- Visual metadata.
- Simulation level.
- Validation status.

---

## MVP Scope

The MVP must prove this workflow:

```text
Create project
→ Add ESP32
→ Add LED/Button/Servo/Motor/Ultrasonic/Battery
→ Wire components
→ Arrange components physically
→ Validate problems
→ Run simple simulation
→ Show virtual controls and serial logs
→ Save project locally
```

### MVP Must Include

- Desktop shell.
- Project create/open/save.
- Local project manifest.
- Component registry.
- Hardware graph.
- Hardware canvas.
- Electrical schematic/canvas.
- 2D physical layout view.
- Problems Panel.
- Basic electrical diagnostics.
- Basic physical layout diagnostics.
- C++ daemon health endpoint.
- Basic simulation runtime.
- PlatformIO detection.
- JSON schema validation.

### MVP Should Not Include Yet

Do not prioritize these before local MVP works:

- Full cloud platform.
- Billing.
- Plugin marketplace payments.
- Full QEMU virtualization.
- ROS/Gazebo replacement.
- Advanced 3D simulation.
- Register-accurate MCU emulation.
- Full SPICE circuit simulation.
- AI-generated global component publishing.
- Enterprise licensing.
- Browser-based full simulator.

---

## Technical Requirements

### Local-First Requirements

- User must be able to create, open, edit, validate, and simulate a local project without cloud dependency.
- Cloud sync must be optional.
- Web portal must not be required for everyday local development after activation.

### Desktop-First Requirements

- Main product is the desktop IDE.
- Web portal is only for marketing, downloads, docs, pricing, accounts, billing, marketplace browsing, and release notes.
- Heavy workloads must run locally.

### Simulation Requirements

- Simulation state belongs to the C++ daemon.
- UI should communicate with daemon through secure local API.
- UI crash should not corrupt project files.
- Simulation loop must be independent of React rendering.

### Security Requirements

Local APIs must:

- Bind to `127.0.0.1` by default.
- Use session tokens or equivalent local authentication.
- Validate all inputs.
- Avoid arbitrary command execution.
- Permission-gate risky operations.
- Never expose real hardware flashing without explicit user approval.
- Never log secrets, tokens, or private credentials.

### Toolchain Requirements

NexusSim supports:

- C
- C++
- Python

NexusSim should detect and integrate with:

- GCC
- Clang
- CMake
- Ninja
- PlatformIO
- ESP-IDF later
- Arduino CLI later
- Python
- venv
- pyright
- ruff

Do not implement a custom compiler or interpreter.

---

## Data Contracts

Schemas are critical. Do not introduce random object shapes.

### Project Manifest Concept

```json
{
  "schemaVersion": "0.1.0",
  "project": {
    "id": "project-id",
    "name": "My Robot",
    "version": "0.1.0"
  },
  "hardwareGraph": {
    "nodes": [],
    "connections": []
  },
  "physicalLayout": {
    "zones": [],
    "placements": []
  },
  "firmware": {
    "bindings": []
  },
  "simulation": {
    "defaultScenario": "default"
  }
}
```

### Component Definition Concept

```json
{
  "id": "sensor.hcsr04.generic",
  "name": "HC-SR04 Ultrasonic Distance Sensor",
  "category": "Sensors/Distance/Ultrasonic",
  "simulationLevel": "functional",
  "pins": [],
  "electrical": {},
  "physical": {},
  "thermal": {},
  "visual": {},
  "validation": {
    "status": "official"
  }
}
```

### Problem / Diagnostic Contract

All diagnostics must follow a consistent structure.

```json
{
  "id": "problem-id",
  "severity": "warning",
  "category": "electrical",
  "message": "HC-SR04 ECHO outputs 5V but ESP32 GPIO is 3.3V tolerant.",
  "reason": "The connected ESP32 pin is not 5V tolerant.",
  "suggestedFix": "Add a voltage divider or logic level shifter.",
  "affectedNodes": ["hcsr04_1", "esp32_1"],
  "affectedConnections": ["wire_4"],
  "affectedFiles": [],
  "ruleId": "electrical.logic_voltage_mismatch"
}
```

Severity levels:

```text
error
warning
info
hint
```

Diagnostics must be specific and useful.

Bad:

```text
Invalid connection.
```

Good:

```text
Warning: HC-SR04 ECHO outputs 5V but ESP32 GPIO 18 is 3.3V tolerant.
Reason: Direct connection may damage the ESP32 input pin.
Suggested fix: Add a voltage divider or logic level shifter.
```

---

## Physical Layout Requirements

NexusSim must support realistic component placement.

### Physical Zones

```text
Bottom / Base Layer
├── Wheels
├── Motors
├── Battery
├── BMS
├── Motor drivers
└── Power distribution

Middle Layer
├── MCU board
├── Expansion board
├── Wiring hub
├── Buck converters
└── Protection circuits

Upper Layer
├── Linux/SBC board
├── AI board
├── Router/Wi-Fi module
├── Heatsink
└── Cooling fan

Front Zone
├── Ultrasonic sensor
├── Camera
├── LiDAR
├── Bumper
└── Status LEDs

Side Zones
├── IR sensors
├── Side sensors
├── Encoders
└── Ventilation

Rear / Service Zone
├── Charging port
├── USB-C/debug port
├── Power switch
└── Pogo charging contacts
```

### MVP Physical Layout Checks

Detect:

- Battery mounted too high.
- Battery not centered.
- Wheels not aligned.
- Motor not aligned with wheel.
- Sensor field of view blocked.
- LiDAR/camera mounted incorrectly.
- Fan airflow blocked.
- Linux/SBC board without cooling clearance.
- Heat source too close to battery.
- Charging/debug port inaccessible.
- High-current wires routed through moving wheel zone.
- Antenna blocked by battery/metal.
- Center of gravity too high.

---

## Electrical / Power Requirements

MVP electrical validation must detect:

- Missing ground.
- Missing power.
- Wrong voltage.
- 5V signal into 3.3V GPIO.
- GPIO overcurrent.
- LED missing resistor.
- Motor directly connected to MCU pin.
- Fan directly connected to MCU pin.
- Servo powered from weak MCU rail.
- Battery peak current insufficient.
- Regulator current limit exceeded.
- Linear regulator overheating risk.
- Buck converter current limit exceeded.
- Common ground missing.
- Backfeeding risk.
- Sleep current drain risk.

Use approximate formulas where appropriate:

```text
power = voltage × current
linear_regulator_loss = (input_voltage - output_voltage) × current
```

---

## Thermal / Cooling Requirements

MVP thermal/cooling validation should detect:

- Linear regulator heat risk.
- Motor driver heat risk.
- SBC without fan/heatsink.
- Fan airflow blocked.
- Battery near heat source.
- Enclosure has no ventilation.
- High ambient temperature risk.
- Fan connected to wrong voltage.
- Fan connected directly to MCU GPIO.
- Fan PWM connected to non-PWM pin.

---

## Auto-Add Requirements

NexusSim must support auto-add functionality.

### Auto-Add Modes

```text
Suggest Only
Auto Add Safe Components
Full Auto-Reconstruct
```

Default must be:

```text
Suggest Only
```

The engine may suggest components from code patterns, but should not silently mutate the hardware graph in MVP.

Example:

```cpp
#define TRIG_PIN 5
#define ECHO_PIN 18
#define SERVO_PIN 13
```

Expected suggestion:

```text
Detected possible HC-SR04 ultrasonic sensor using GPIO 5 and GPIO 18.
Detected possible servo using GPIO 13.
Suggest adding HC-SR04 and SG90 servo to hardware graph.
```

All auto-add actions must be reversible.

---

## Local API Requirements

The desktop app communicates with the daemon through local APIs.

MVP may use HTTP + WebSocket.

Required endpoints:

```text
GET  /health
POST /project/load
POST /simulation/start
POST /simulation/pause
POST /simulation/reset
GET  /simulation/state
GET  /problems
GET  /logs
POST /sensor/set-value
POST /gpio/write
GET  /gpio/read
```

Telemetry WebSocket:

```text
/ws/telemetry
```

All API request/response shapes must be documented in `docs/daemon-api.md` and should be backed by schemas where practical.

---

## Testing Strategy

### JavaScript / TypeScript

Use Vitest or Jest.

Test:

- Schema validation.
- Project loading/saving.
- Component registry validation.
- Validator rules.
- Store state transitions.
- Utility functions.
- Problems Panel rendering.
- Hardware graph operations.
- Physical layout rules.

### C++ Daemon

Use GoogleTest and CTest.

Test:

- Graph logic.
- Electrical rules.
- Physical layout rules.
- Thermal estimation.
- Simulation clock.
- API contracts.
- Serialization/deserialization.
- Error messages.

### Integration Tests

Test:

- Desktop-to-daemon health check.
- Project load/save.
- Component registry load.
- Validation pipeline.
- Problems Panel data flow.
- Daemon API contract against schema.

Minimum rule:

> Every new engine must include tests before it is considered complete.

---

## Build and CI/CD

Check root `package.json` for:

- Workspace definition.
- Shared scripts.
- Package-specific scripts.
- Version management strategy.

CI should run:

```text
TypeScript type check
Frontend lint
Frontend build
Unit tests
C++ configure/build
C++ tests
Schema validation
Component registry validation
Formatting checks
```

Do not allow broken schemas or invalid components into the main branch.

---

## Coding Standards

### General

All code must be:

- Clear.
- Modular.
- Typed.
- Testable.
- Production-oriented.
- Easy to debug.
- Easy to extend.
- Safe by default.
- Explicit about errors.

Avoid:

- Giant files.
- Hidden global state.
- Silent failures.
- Magic numbers.
- Hardcoded paths.
- UI-driven business logic.
- Simulation logic in frontend.
- Duplicated schemas.
- Weak error messages.
- Temporary hacks without TODO context.

### Naming

Use descriptive names.

Good:

```text
HardwareGraph
ComponentDefinition
ComponentInstance
ElectricalProblem
PhysicalLayoutRule
PowerRailEngine
SimulationClock
ToolchainDetector
```

Bad:

```text
Manager
Helper
Utils
Data
Thing
Processor
MainLogic
```

Generic names are allowed only when scoped clearly, such as `JsonUtils` or `PathUtils`.

### Error Handling

Every operation that can fail must return or throw meaningful errors.

Errors should include:

- What failed.
- Why it failed if known.
- What the user/developer can do.
- Related file/component/wire/code location if available.

Example:

```text
Failed to load component definition: sensor.hcsr04.generic
Reason: Missing required pin field: ECHO.type
File: packages/component-registry/sensors/hcsr04.json
```

### Logging

Use structured logs where possible.

Log levels:

```text
trace
debug
info
warn
error
critical
```

Do not log secrets, auth tokens, license keys, or private project content unnecessarily.

---

## TypeScript / React Guidelines

Use strict TypeScript.

Required:

- No implicit `any`.
- Prefer discriminated unions for state.
- Prefer typed service interfaces.
- Use Zod or JSON schema validation for external/project data.
- Keep shared types in `packages/schema` or generated type packages.

Avoid:

- Unsafe casts.
- Deeply nested state.
- Business logic inside React components.
- Direct file system assumptions in frontend UI.
- Runtime simulation loops in React state.

Recommended desktop structure:

```text
apps/desktop/src/
├── app/
├── components/
├── features/
│   ├── project/
│   ├── hardware-canvas/
│   ├── physical-layout/
│   ├── problems/
│   ├── component-library/
│   ├── simulation/
│   └── toolchains/
├── services/
├── stores/
├── hooks/
└── types/
```

Recommended stores:

- Project store.
- Hardware graph store.
- Physical layout store.
- Problems store.
- Simulation store.
- Toolchain store.
- UI layout store.

---

## C++ Daemon Guidelines

Use C++20 minimum.

Use:

- RAII.
- Clear ownership.
- `std::unique_ptr` for exclusive ownership.
- `std::shared_ptr` only when shared ownership is necessary.
- `std::optional`.
- `std::variant`.
- `enum class`.
- `const` correctness.
- Strong types where useful.

Avoid:

- Raw owning pointers.
- Manual memory management unless necessary.
- Global mutable state.
- Undefined behavior.
- Macros for logic.
- Thread-unsafe shared state.

Recommended daemon module structure:

```text
daemon/
├── src/
│   ├── main.cpp
│   ├── api/
│   ├── graph/
│   ├── electrical/
│   ├── thermal/
│   ├── physical/
│   ├── simulation/
│   ├── diagnostics/
│   ├── telemetry/
│   └── utils/
├── include/
└── tests/
```

The daemon should own active runtime simulation state. It should not own billing, cloud accounts, marketplace UI, or React state.

---

## Documentation Requirements

Every major feature must include or update documentation.

Required docs:

```text
docs/architecture.md
docs/roadmap.md
docs/engines.md
docs/component-format.md
docs/project-format.md
docs/daemon-api.md
docs/physical-layout.md
docs/electrical-power-engine.md
docs/thermal-cooling-engine.md
docs/toolchain-manager.md
docs/diagnostics.md
```

Do not rely only on code comments for architecture knowledge.

---

## Implementation Order

Follow this order unless explicitly instructed otherwise:

```text
1. Monorepo foundation
2. Desktop app shell
3. C++ daemon health endpoint
4. Project schema
5. Component schema
6. Component registry MVP
7. Hardware graph model
8. Hardware canvas MVP
9. Physical layout model
10. Physical layout view MVP
11. Diagnostics / Problems model
12. Electrical validation rules MVP
13. Physical layout validation rules MVP
14. Desktop ↔ daemon communication
15. Basic simulation runtime
16. PlatformIO detection
17. Code-to-hardware inference MVP
18. Toolchain manager MVP
19. Thermal/cooling MVP
20. MCP server later
21. Plugin system later
```

---

## First Demo Target

The first demo should be:

```text
ESP32 Smart Distance Gate
```

Components:

- ESP32 DevKit
- HC-SR04 ultrasonic sensor
- SG90 servo
- LED
- Button
- Battery
- Buck converter
- Optional cooling fan
- Physical chassis/base

Demo workflow:

```text
1. Create NexusSim project.
2. Add ESP32.
3. Add ultrasonic sensor.
4. Add servo.
5. Add LED.
6. Add battery and buck converter.
7. Arrange components physically.
8. Wire everything.
9. NexusSim warns: HC-SR04 ECHO is 5V into ESP32 3.3V GPIO.
10. NexusSim warns if battery is too high or sensor direction is blocked.
11. User fixes issues.
12. Start simulation.
13. Distance slider controls ultrasonic value.
14. Servo angle changes.
15. LED turns on/off.
16. Serial monitor shows simulated logs.
17. Export BOM/problems report.
```

This demo proves:

- Visual hardware design.
- Electrical diagnostics.
- Physical layout diagnostics.
- Simulation.
- Virtual controls.
- Developer productivity.

---

## How Claude Should Work on This Repository

When working on this repo, Claude must:

1. Read `CLAUDE.md` first.
2. Respect the architecture and engine boundaries.
3. Avoid random unrelated changes.
4. Prefer small, production-grade steps.
5. Keep code modular and typed.
6. Update docs when architecture changes.
7. Add tests when adding logic.
8. Use existing schemas or update schemas first.
9. Keep UI logic separate from engine logic.
10. Keep simulation logic out of React components.
11. Keep daemon logic out of frontend state.
12. Preserve local-first behavior.
13. Avoid cloud dependency in core flows.
14. Avoid heavy dependencies without justification.
15. Explain tradeoffs when choosing libraries.
16. Never hardcode user-specific paths.
17. Never expose unsafe APIs.
18. Never silently swallow errors.
19. Never skip validation for project/component files.
20. Never implement a compiler/interpreter from scratch.

---

## Code Review Checklist

Before completing any task, verify:

```text
Architecture
[ ] Does this follow engine boundaries?
[ ] Is simulation logic outside the frontend?
[ ] Is project data schema-driven?
[ ] Is local-first behavior preserved?

Code Quality
[ ] Is the code typed?
[ ] Are errors meaningful?
[ ] Are functions/classes small enough?
[ ] Is naming clear?
[ ] Are magic numbers avoided or documented?

Testing
[ ] Are unit tests added for logic?
[ ] Are schema changes tested?
[ ] Are edge cases handled?

Security
[ ] Are local APIs protected?
[ ] Are inputs validated?
[ ] Are risky operations permission-gated?
[ ] Are secrets avoided in logs?

UX
[ ] Are diagnostics clear?
[ ] Are suggested fixes useful?
[ ] Does the Problems Panel receive structured data?
[ ] Can the user understand what failed and how to fix it?

Maintainability
[ ] Are docs updated?
[ ] Are contracts stable?
[ ] Is the implementation extendable?
```

---

## Non-Negotiable Rules

These rules must not be violated:

1. Do not put simulation authority in the React frontend.
2. Do not make cloud required for local project creation, validation, or simulation.
3. Do not build custom compilers/interpreters.
4. Do not allow unsafe local command execution by default.
5. Do not publish AI-generated components globally without human validation later.
6. Do not hardcode component behavior only in UI.
7. Do not create component definitions without schema validation.
8. Do not treat physical layout as optional; it is a core NexusSim differentiator.
9. Do not ignore electrical, thermal, or physical safety warnings.
10. Do not produce vague diagnostics.
11. Do not silently mutate the hardware graph from code inference without user approval.
12. Do not mix component registry data with UI component libraries.
13. Do not make the web portal the main product.
14. Do not introduce a new data shape without schema updates.
15. Do not skip tests for engine-level logic.

---

## Current MVP Priority

The current highest-priority work is:

```text
1. Create monorepo.
2. Create Tauri desktop app.
3. Create C++ daemon skeleton.
4. Add project schema.
5. Add component schema.
6. Add first component registry files.
7. Add hardware graph model.
8. Add basic Problems model.
9. Add physical layout model.
10. Add first validation rules.
```

Focus on building the local foundation first.

---

## Final Reminder

NexusSim must feel like:

```text
VS Code / IntelliJ
+
PlatformIO
+
hardware schematic intelligence
+
physical robot layout intelligence
+
electrical/power/thermal diagnostics
+
local simulation daemon
+
AI-agent-ready project context
```

Build slowly, but build the architecture correctly from day one.
