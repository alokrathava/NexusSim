# The Ten Core Engines

Each engine owns a specific domain of NexusSim functionality.

## 1. Project Engine

**Responsibility:** Project lifecycle management.

- Create projects
- Open projects
- Save projects
- Autosave
- Project manifest validation
- Firmware bindings

**Status:** TODO(nexussim-mvp)

## 2. Code Intelligence Engine

**Responsibility:** Source code analysis and diagnostics.

Use existing tools:
- `clangd` for C/C++
- `pyright` or `basedpyright` for Python
- `clang-tidy` for linting
- `clang-format` for formatting

Do not build a compiler from scratch.

**Status:** TODO(nexussim-mvp)

## 3. Code-to-Hardware Inference Engine

**Responsibility:** Detect hardware usage patterns from code.

Detect:
- GPIO usage
- PWM usage
- UART/I2C/SPI/CAN usage
- Servo/motor/sensor patterns
- PlatformIO board config
- Missing components

**Mode:** Suggest-only, never auto-mutate hardware graph without approval.

**Status:** TODO(nexussim-mvp)

## 4. Hardware Graph Engine

**Responsibility:** Manage component nodes and connections.

- Component instances (nodes)
- Connections (wires)
- Pin assignments
- Topology queries
- Graph validation

**Status:** TODO(nexussim-mvp)

## 5. Electrical / Power Engine

**Responsibility:** Electrical analysis and safety checks.

Detect:
- Missing ground
- Voltage mismatches
- Current overload
- GPIO overcurrent
- Regulator overload
- Brownout risk
- Backfeeding
- Missing resistors
- Common ground issues

Use approximate models, not full SPICE.

**Status:** TODO(nexussim-mvp)

## 6. Thermal / Cooling Engine

**Responsibility:** Thermal analysis and cooling validation.

Detect:
- Thermal throttling risk
- Regulator heating
- Motor driver heating
- Heatsink requirements
- Fan adequacy
- Battery thermal safety
- Thermal shutdown risk

Use approximate thermal models.

**Status:** TODO(nexussim-mvp)

## 7. Simulation Runtime Engine

**Responsibility:** Execute simulation in C++ daemon.

Includes:
- Simulation clock
- GPIO state machine
- PWM simulation
- UART/I2C/SPI/CAN stubs
- Sensor value injection
- Fault injection
- Telemetry collection

Belongs in: `daemon/`

**Status:** TODO(nexussim-mvp)

## 8. Diagnostics / Problems Engine

**Responsibility:** Aggregate all problems and present them.

- Collect errors/warnings/info/hints
- Deduplicate
- Rank severity
- Attach affected components/files/pins
- Suggest fixes
- Feed Problems Panel

**Status:** Partial (validator-core placeholder exists)

## 9. Toolchain / Build Engine

**Responsibility:** Detect and manage build tools.

Detect:
- GCC, Clang, MSVC
- CMake, Ninja
- PlatformIO, Arduino CLI
- Python, venv
- pyright, ruff

Show toolchain health clearly.

**Status:** TODO(nexussim-mvp)

## 10. Physical Layout / Mechanical Arrangement Engine

**Responsibility:** Component arrangement and mechanical validation.

Validate:
- Battery placement (center, low)
- Wheel/motor alignment
- Sensor field of view
- LiDAR/camera obstruction
- Fan airflow
- Thermal clearance
- Cable routing
- Center of gravity
- Moving part clearance
- Heat source proximity to battery

Start with 2D layered view (top/side).

**Status:** TODO(nexussim-mvp)

## Design Principle

Each engine:

1. **Owns its domain** — Clear responsibilities
2. **Validates its state** — Catches errors early
3. **Produces diagnostics** — Specific, actionable problems
4. **Is testable** — Unit tests for all rules
5. **Is extensible** — Can add rules without breaking others

## Implementation Order

Follow this order (from CLAUDE.md):

```text
1. Monorepo foundation ✓
2. Desktop app shell
3. C++ daemon health endpoint ✓
4. Project schema ✓
5. Component schema ✓
6. Component registry MVP ✓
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
