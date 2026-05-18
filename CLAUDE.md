# CLAUDE.md

Guidance for Claude Code when working in the NexusSim repository.

---

## Product Summary

NexusSim is a **local-first, desktop-first, plugin-powered IDE for IoT, robotics, embedded Linux, and cyber-physical systems**.

It lets developers build, wire, arrange, simulate, debug, and validate full hardware-software systems locally before using real hardware.

Positioning:

> NexusSim is the local-first, plugin-powered IDE for IoT, robotics, embedded Linux, and cyber-physical systems — enabling developers to build, wire, simulate, debug, and validate full hardware-software systems before touching physical hardware.

NexusSim is not only a circuit simulator. It is a full **code + hardware + electrical + physical + thermal + simulation IDE**.

---

## Repository Structure

```text
nexussim/
├── apps/
│   └── desktop/                    # Tauri + React + TypeScript desktop IDE
├── packages/
│   ├── component-registry/         # Hardware component definitions
│   ├── schema/                     # JSON schemas and generated types
│   ├── shared/                     # Shared TypeScript utilities
│   ├── validator-core/             # TS clients/wrappers only; no core engines
│   └── plugin-sdk/                 # Future plugin SDK
├── daemon/                         # C++ daemon and core engines
│   ├── include/nexussim/
│   ├── src/
│   ├── tests/
│   └── CMakeLists.txt
├── plugins/                        # Future official plugins
├── tools/
├── docs/
├── examples/
├── .github/
├── .vscode/
├── CLAUDE.md
├── README.md
├── package.json
└── .gitignore
```

---

## Architecture

```text
NexusSim Desktop IDE
        ↓
Tauri / Rust Native Bridge
        ↓
Local C++ Simulation Daemon
        ↓
C++ Project + Graph + Electrical + Thermal + Physical + Simulation Engines
```

The frontend must not become the simulation engine.

The **C++ daemon** owns project truth, runtime state, validation, diagnostics, and simulation behavior.

The **desktop app** owns UI, visualization, project editing UX, and orchestration.

The **Tauri/Rust layer** owns secure desktop bridge, filesystem permissions, native process launching, daemon lifecycle, and OS integration.

---

## Engine Implementation Language Policy

### Core Rule

```text
If logic affects project truth, validation, simulation, diagnostics, runtime behavior, physical layout, electrical modeling, thermal modeling, hardware state, or system correctness, implement it in C++.

If logic affects UI rendering, panels, forms, menus, visual interaction, frontend state display, or user-facing views, implement it in TypeScript/React.

If logic is secure desktop bridge, filesystem permissioning, process launching, installer support, native OS integration, or daemon lifecycle management, implement it in Rust/Tauri.

If logic is AI-agent or MCP integration, TypeScript may be used only as a client/orchestration wrapper over the C++ daemon.
```

### Non-Negotiable Engine Rule

Do **not** implement a NexusSim engine in TypeScript unless explicitly instructed.

When asked to implement an engine, default to C++ inside `daemon/`.

Correct pattern:

```text
React UI
  ↓
TypeScript client/service
  ↓
Tauri/Rust bridge or local daemon API
  ↓
C++ daemon engine
  ↓
Structured result / diagnostics
  ↓
React UI displays result
```

Incorrect pattern:

```text
React UI
  ↓
TypeScript service
  ↓
TypeScript engine owns project/simulation/validation logic
```

### Implementation Decision Table

| Feature / Logic                    | Correct Location                      | Language                 |
| ---------------------------------- | ------------------------------------- | ------------------------ |
| Create/open/save project workspace | `daemon/src/project`                  | C++                      |
| Project manifest validation core   | `daemon/src/project` or schema bridge | C++                      |
| Hardware graph mutation            | `daemon/src/graph`                    | C++                      |
| Electrical validation              | `daemon/src/electrical`               | C++                      |
| Power/current estimation           | `daemon/src/electrical`               | C++                      |
| Thermal/cooling estimation         | `daemon/src/thermal`                  | C++                      |
| Physical layout validation         | `daemon/src/physical`                 | C++                      |
| Simulation loop                    | `daemon/src/simulation`               | C++                      |
| Diagnostics aggregation            | `daemon/src/diagnostics`              | C++                      |
| UI canvas rendering                | `apps/desktop`                        | TypeScript/React         |
| Problems Panel UI                  | `apps/desktop`                        | TypeScript/React         |
| Project Explorer UI                | `apps/desktop`                        | TypeScript/React         |
| Calling daemon APIs from UI        | `apps/desktop/src/services`           | TypeScript               |
| Tauri command bridge               | `apps/desktop/src-tauri`              | Rust                     |
| Starting daemon process            | `apps/desktop/src-tauri`              | Rust                     |
| MCP server wrapper                 | `packages/mcp-server` or equivalent   | TypeScript               |
| Component JSON definitions         | `packages/component-registry`         | JSON                     |
| Schema definitions                 | `packages/schema`                     | JSON Schema / TS tooling |

---

## C++ Daemon Engine Layout

Core engines belong in `daemon/`.

```text
daemon/
├── include/nexussim/
│   ├── project/
│   ├── graph/
│   ├── electrical/
│   ├── physical/
│   ├── thermal/
│   ├── simulation/
│   ├── diagnostics/
│   └── telemetry/
└── src/
    ├── project/
    ├── graph/
    ├── electrical/
    ├── physical/
    ├── thermal/
    ├── simulation/
    ├── diagnostics/
    └── telemetry/
```

Use C++20 minimum.

Use RAII, `std::filesystem`, `std::optional`, `std::variant`, `enum class`, const correctness, clear ownership, and meaningful error models.

Avoid raw owning pointers, global mutable state, undefined behavior, platform-specific hardcoded paths, and hidden simulation state.

---

## Core Engines

```text
1. Project Engine
2. Code Intelligence Engine
3. Code-to-Hardware Inference Engine
4. Hardware Graph Engine
5. Electrical / Power Engine
6. Thermal / Cooling Engine
7. Simulation Runtime Engine
8. Diagnostics / Problems Engine
9. Toolchain / Build Engine
10. Physical Layout / Mechanical Arrangement Engine
```

### 1. Project Engine

C++ location:

```text
daemon/src/project
daemon/include/nexussim/project
```

Responsibilities:

- Create projects.
- Open projects.
- Save projects.
- Manage `nexus.project.json`.
- Manage project folder structure.
- Track component references.
- Track firmware bindings.
- Track simulation settings.
- Track physical layout state.
- Validate/resolve project paths.
- Ensure project workspace exists.

The Project Engine owns local project truth.

### 2. Code Intelligence Engine

Use existing tools:

```text
clangd
clang-tidy
clang-format
pyright or basedpyright
ruff
```

Responsibilities:

- C/C++/Python diagnostics.
- Syntax/type/static analysis.
- Missing imports.
- Formatting.
- Go to definition.
- Find references.
- Build diagnostics.

Do not build a compiler, interpreter, or language server from scratch.

### 3. Code-to-Hardware Inference Engine

Core inference must be C++ if it affects hardware graph truth or diagnostics.

Responsibilities:

- Detect GPIO, PWM, UART, I2C, SPI, CAN usage.
- Detect servo/motor/ultrasonic/Python GPIO patterns.
- Read PlatformIO board config.
- Find missing hardware components.
- Find code-to-wiring mismatches.

Default behavior: **suggest-only**.

Example:

```cpp
servo.attach(13);
```

Expected:

```text
Servo motor likely connected to GPIO 13.
Suggest adding a generic servo to the hardware graph.
```

Do not silently mutate the hardware graph.

### 4. Hardware Graph Engine

C++ location:

```text
daemon/src/graph
daemon/include/nexussim/graph
```

Owns virtual hardware connections:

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

### 5. Electrical / Power Engine

C++ location:

```text
daemon/src/electrical
daemon/include/nexussim/electrical
```

MVP uses rule-based validation and approximate models, not full SPICE.

Detect:

- Missing ground/power.
- Wrong voltage.
- 5V signal into 3.3V GPIO.
- GPIO overcurrent.
- LED missing resistor.
- Motor/fan directly connected to MCU pin.
- Servo powered from weak MCU rail.
- Battery peak current insufficient.
- Regulator/buck overload.
- Linear regulator heating risk.
- Brownout risk.
- Short circuit risk.
- Backfeeding risk.
- Common ground missing.
- Sleep current drain risk.

Approximate formulas:

```text
power = voltage × current
linear_regulator_loss = (input_voltage - output_voltage) × current
```

### 6. Thermal / Cooling Engine

C++ location:

```text
daemon/src/thermal
daemon/include/nexussim/thermal
```

Detect:

- Linear regulator heat risk.
- Motor driver heat risk.
- SBC without fan/heatsink.
- Fan airflow blocked.
- Battery near heat source.
- Enclosure without ventilation.
- High ambient temperature risk.
- Fan wrong voltage.
- Fan connected directly to MCU GPIO.
- Fan PWM connected to non-PWM pin.

### 7. Simulation Runtime Engine

C++ location:

```text
daemon/src/simulation
daemon/include/nexussim/simulation
```

Owns:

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

Simulation state must not live in React.

### 8. Diagnostics / Problems Engine

C++ location:

```text
daemon/src/diagnostics
daemon/include/nexussim/diagnostics
```

Responsibilities:

- Collect errors, warnings, info, and hints.
- Deduplicate/rank problems.
- Attach affected files, code lines, components, pins, wires, and layout zones.
- Provide suggested fixes.
- Feed Problems Panel via structured daemon responses.

Problem categories:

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

Severity:

```text
error
warning
info
hint
```

Diagnostics must be useful.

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

### 9. Toolchain / Build Engine

Hybrid engine:

- C++/Rust for native detection and secure execution.
- TypeScript for UI/client orchestration only.
- C++ daemon receives normalized diagnostics that affect NexusSim truth.

Detect/integrate:

```text
GCC
Clang
CMake
Ninja
PlatformIO
ESP-IDF later
Arduino CLI later
Python
venv
pyright
ruff
```

Responsibilities:

- Run builds through approved secure paths.
- Parse compiler errors.
- Manage Python virtual environments.
- Show toolchain health.

Do not require users to manually fix everything before starting.

### 10. Physical Layout / Mechanical Arrangement Engine

C++ location:

```text
daemon/src/physical
daemon/include/nexussim/physical
```

Supports physical arrangement for robot/IoT/embedded systems.

Component examples:

- Wheels, motors, battery, BMS, motor drivers.
- Power distribution, MCU boards, expansion boards.
- Linux/SBC boards, AI boards, router/Wi-Fi modules.
- Heatsinks, cooling fans.
- Ultrasonic sensors, cameras, LiDAR, bumpers, IR sensors, LEDs.
- Charging ports, debug ports, pogo contacts, service access points.

Validate:

- Battery low/center placement.
- Wheel/motor alignment.
- Sensor field of view/direction.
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

MVP starts with **2D layered top/side physical layout**, not 3D.

---

## Physical Layout Zones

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

MVP physical checks:

- Battery too high or off-center.
- Wheels not aligned.
- Motor not aligned with wheel.
- Sensor field of view blocked.
- LiDAR/camera mounted incorrectly.
- Fan airflow blocked.
- SBC without cooling clearance.
- Heat source too close to battery.
- Charging/debug port inaccessible.
- High-current wires routed through moving wheel zone.
- Antenna blocked by battery/metal.
- Center of gravity too high.

---

## Frontend: `apps/desktop`

Use:

```text
Tauri
React
TypeScript
Vite
Tailwind CSS
shadcn/ui
Monaco Editor
React Flow or custom SVG/canvas
Zustand or Redux Toolkit
```

Frontend responsibilities:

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

Recommended structure:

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

Stores are UI/view state only. They must not become authoritative engine state.

TypeScript rules:

- Strict TypeScript.
- No implicit `any`.
- Prefer discriminated unions.
- Prefer typed service interfaces.
- Keep shared types in `packages/schema` or generated packages.
- Avoid unsafe casts and business logic in React components.
- Avoid runtime simulation loops in React state.
- Avoid authoritative validation in TypeScript.

---

## Tauri / Rust Layer

Responsible for:

- Secure filesystem access.
- Process management.
- Starting/stopping daemon.
- Local permissions.
- Toolchain detection helpers.
- Installer/update helpers later.

Rust must not duplicate C++ engine logic unless explicitly justified.

---

## Schema and Contracts

`packages/schema` defines contracts for:

- `nexus.project.json`.
- Component definitions.
- Hardware graph.
- Physical layout.
- Diagnostics/problems.
- Simulation config.
- Plugin manifests.
- Daemon API request/response contracts.

Schemas are contracts, not engines.

Do not introduce random object shapes.

### Project Manifest Concept

```json
{
  "schemaVersion": "0.1.0",
  "project": {
    "id": "project-id",
    "name": "My Robot",
    "version": "0.1.0",
    "createdAt": "2026-01-01T00:00:00.000Z",
    "updatedAt": "2026-01-01T00:00:00.000Z"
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
    "defaultScenario": "default",
    "scenarios": []
  },
  "metadata": {
    "generator": "nexussim-project-engine",
    "generatorVersion": "0.1.0"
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

### Diagnostic Contract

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

---

## Component Registry

`packages/component-registry` contains hardware component definitions, not React components.

MVP components:

- ESP32 DevKit.
- Generic Arduino-compatible board.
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

MVP workflow:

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

MVP must include:

- Desktop shell.
- C++ Project Engine.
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

Do not prioritize before local MVP works:

- Full cloud platform.
- Billing.
- Plugin marketplace payments.
- Full QEMU virtualization.
- ROS/Gazebo replacement.
- Advanced 3D simulation.
- Register-accurate MCU emulation.
- Full SPICE simulation.
- AI-generated global component publishing.
- Enterprise licensing.
- Browser-based full simulator.

---

## Auto-Add Requirements

Supported modes:

```text
Suggest Only
Auto Add Safe Components
Full Auto-Reconstruct
```

Default must be:

```text
Suggest Only
```

Example code:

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

The desktop app communicates with the daemon through local APIs or Tauri bridge.

Future endpoints:

```text
GET  /health
POST /project/load
POST /project/create
POST /project/save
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

Telemetry:

```text
/ws/telemetry
```

Local APIs must:

- Bind to `127.0.0.1` by default.
- Use session tokens or equivalent local auth.
- Validate all inputs.
- Avoid arbitrary command execution.
- Permission-gate risky operations.
- Never expose flashing without explicit approval.
- Never log secrets, tokens, or private credentials.

Document API shapes in:

```text
docs/daemon-api.md
```

Back contracts with schemas where practical.

---

## Development Commands

Root:

```bash
npm install
npm run dev
npm run build
npm run test
npm run lint
npm run typecheck
npm run format
npm run validate
```

Workspace examples:

```bash
npm run -w apps/desktop dev
npm run -w apps/desktop build
npm run -w apps/desktop test
npm run -w apps/desktop lint

npm run -w packages/schema build
npm run -w packages/schema test

npm run -w packages/validator-core build
npm run -w packages/validator-core test

npm run -w packages/shared build
npm run -w packages/shared test

npm run -w packages/component-registry validate
npm run -w packages/component-registry test
```

C++ daemon:

```bash
cd daemon
cmake -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

Windows Debug binaries may be in:

```text
daemon/build/Debug/
```

---

## Testing Strategy

### TypeScript

Use Vitest or Jest.

Test:

- Schema validation.
- Component registry validation.
- Store state transitions.
- Utility functions.
- Problems Panel rendering.
- Client wrappers.

Do not test authoritative engine logic in TypeScript unless it is a client/wrapper test.

### C++ Daemon

Use GoogleTest or simple CTest executable tests.

Test:

- Project Engine.
- Graph logic.
- Electrical rules.
- Physical layout rules.
- Thermal estimation.
- Simulation clock.
- API contracts.
- Serialization/deserialization.
- Error messages.

Minimum rule:

> Every new engine must include C++ tests before it is considered complete.

### Integration

Test:

- Desktop-to-daemon health check.
- Project create/open/save through daemon/bridge.
- Component registry load.
- Validation pipeline.
- Problems Panel data flow.
- Daemon API contract against schema.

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

---

## Documentation Requirements

Every major feature must update docs when architecture changes.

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
4. C++ Project Engine
5. Project schema alignment
6. Component schema
7. Component registry MVP
8. C++ Hardware Graph Engine model
9. Hardware canvas MVP client/view
10. C++ Physical Layout model
11. Physical layout view MVP client/view
12. C++ Diagnostics / Problems model
13. C++ Electrical validation rules MVP
14. C++ Physical layout validation rules MVP
15. Desktop ↔ daemon communication
16. Basic C++ simulation runtime
17. PlatformIO detection
18. Code-to-hardware inference MVP
19. Toolchain manager MVP
20. Thermal/cooling MVP
21. MCP server later
22. Plugin system later
```

---

## First Demo Target

Demo: **ESP32 Smart Distance Gate**

Components:

- ESP32 DevKit.
- HC-SR04 ultrasonic sensor.
- SG90 servo.
- LED.
- Button.
- Battery.
- Buck converter.
- Optional cooling fan.
- Physical chassis/base.

Workflow:

```text
1. Create NexusSim project.
2. Add ESP32.
3. Add ultrasonic sensor.
4. Add servo.
5. Add LED.
6. Add battery and buck converter.
7. Arrange components physically.
8. Wire everything.
9. Warn: HC-SR04 ECHO is 5V into ESP32 3.3V GPIO.
10. Warn if battery is too high or sensor direction is blocked.
11. User fixes issues.
12. Start simulation.
13. Distance slider controls ultrasonic value.
14. Servo angle changes.
15. LED turns on/off.
16. Serial monitor shows simulated logs.
17. Export BOM/problems report.
```

This proves visual hardware design, electrical diagnostics, physical layout diagnostics, simulation, virtual controls, and developer productivity.

---

## Coding Standards

All code must be:

- Clear.
- Modular.
- Typed or strongly modeled.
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

Naming examples:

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
ProjectEngine
ProjectWorkspace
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

Generic names are allowed only when scoped clearly, such as `JsonUtils`.

Errors should include:

- What failed.
- Why it failed if known.
- What to do.
- Related file/component/wire/code location if available.

Example:

```text
Failed to load component definition: sensor.hcsr04.generic
Reason: Missing required pin field: ECHO.type
File: packages/component-registry/sensors/hcsr04.json
```

Logging:

- Use structured logs where possible.
- Levels: `trace`, `debug`, `info`, `warn`, `error`, `critical`.
- Never log secrets, auth tokens, license keys, or private credentials.

---

## How Claude Should Work

When working on this repo, Claude must:

1. Read `CLAUDE.md` first.
2. Respect architecture and engine boundaries.
3. Implement engines in C++ by default.
4. Avoid unrelated changes.
5. Prefer small, production-grade steps.
6. Keep code modular and typed.
7. Update docs when architecture changes.
8. Add C++ tests for engine logic.
9. Use or update schemas first.
10. Keep UI logic separate from engine logic.
11. Keep simulation logic out of React.
12. Keep daemon truth out of frontend state.
13. Preserve local-first behavior.
14. Avoid cloud dependency in core flows.
15. Avoid heavy dependencies without justification.
16. Explain library tradeoffs.
17. Never hardcode user-specific paths.
18. Never expose unsafe APIs.
19. Never swallow errors silently.
20. Never skip validation for project/component files.
21. Never implement a compiler/interpreter from scratch.
22. Never implement authoritative engines in TypeScript unless explicitly instructed.

---

## Code Review Checklist

```text
Architecture
[ ] Does this follow engine boundaries?
[ ] If this is engine logic, is it C++?
[ ] Is simulation logic outside the frontend?
[ ] Is project data schema-driven?
[ ] Is local-first behavior preserved?

Code Quality
[ ] Is the code typed / strongly modeled?
[ ] Are errors meaningful?
[ ] Are functions/classes small enough?
[ ] Is naming clear?
[ ] Are magic numbers avoided or documented?

Testing
[ ] Are C++ tests added for engine logic?
[ ] Are TS tests only for TS/UI/client logic?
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

1. Do not put simulation authority in React.
2. Do not make cloud required for local project creation, validation, or simulation.
3. Do not build custom compilers/interpreters.
4. Do not allow unsafe local command execution by default.
5. Do not publish AI-generated components globally without human validation later.
6. Do not hardcode component behavior only in UI.
7. Do not create component definitions without schema validation.
8. Do not treat physical layout as optional.
9. Do not ignore electrical, thermal, or physical safety warnings.
10. Do not produce vague diagnostics.
11. Do not silently mutate hardware graph from code inference.
12. Do not mix component registry data with UI component libraries.
13. Do not make the web portal the main product.
14. Do not introduce a new data shape without schema updates.
15. Do not skip tests for engine-level logic.
16. Do not implement core engines in TypeScript unless explicitly instructed.
17. Do not duplicate C++ engine truth in TypeScript clients.
18. Do not break daemon health/version/help commands when adding modules.

---

## Current MVP Priority

```text
1. Create monorepo.
2. Create Tauri desktop app.
3. Create C++ daemon skeleton.
4. Implement C++ Project Engine.
5. Add project schema alignment.
6. Add component schema.
7. Add first component registry files.
8. Add C++ Hardware Graph model.
9. Add basic Problems model in C++.
10. Add C++ Physical Layout model.
11. Add first C++ validation rules.
```

Focus on the local C++ engine foundation first.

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
local C++ simulation daemon
+
AI-agent-ready project context
```

Build slowly, but keep the architecture correct from day one.
