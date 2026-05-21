# NexusSim Alpha Build Notes

**Version:** 0.1.0-alpha  
**Date:** 2026-05-21  
**Status:** Daemon CLI available. Native desktop binary not yet available (Tauri not scaffolded).

---

## What Is Included

### C++ Daemon (`nexussim_daemon`)

The full NexusSim engine stack as a command-line daemon:

- Project Engine — create/open/validate projects
- Hardware Graph Engine — topology model
- Electrical Engine — schematic + electrical validation (11 rules)
- Power Engine — power graph, current/runtime analysis (10 rules)
- Physical Layout Engine — 2D layered placement
- Thermal/Cooling Engine — heat risk analysis
- Diagnostics Engine — structured error/warning output
- Firmware Engine — PlatformIO/Arduino/CMake detection
- Simulation Runtime Engine — state machine, GPIO, virtual components (LED, Button, Servo, DC Motor, Ultrasonic)
- Network Engine — virtual networks, IP/CIDR validation
- Plugin Engine — manifest discovery, version compat
- MCP Server Engine — 9 tools, 6 resources, AI agent bridge
- Import/Export Engine — `.nxs` archive format

**Test coverage:** 18/18 tests passing.

**10 JSON-native commands** (others return human-readable text):
`--health`, `--engines`, `create-project`, `open-project`, `validate-project`,
`validate-electrical`, `validate-all`, `diagnostics-summary`, `runtime-snapshot`,
`network-topology`.

### Web Preview (Vite/React)

The desktop UI frontend runs as a web app in mock mode:

- Welcome Screen
- New Project Wizard (6-step, Android Studio-style)
- IDE Shell (menu bar, toolbar, activity bar, panels)
- Project Explorer
- Component Library (25 built-in components)
- Hardware Topology Editor (SVG canvas, pan/zoom)
- Wiring Diagram Editor
- Schematic Editor
- Power Analysis Editor
- Physical Layout Editor (6 layers, FOV cones, center-of-gravity)
- Firmware Editor (Monaco-based)
- Runtime Simulation Editor (component state cards, sensor injection)
- Network Topology Editor (SVG tree, path resolution)
- Problems Panel (severity filter, search)
- Plugin Manager, MCP Panel, Git Panel
- Settings Dialog (13 sections)

---

## What Is NOT Included

- **Native desktop app** — Tauri not yet scaffolded; no `.exe`, `.dmg`, or `.AppImage` available.
- **Live daemon connection** — all UI data is mock until Tauri bridge is wired.
- **Hardware graph mutations** — add/remove component and wire daemon commands not yet implemented.
- **Firmware build** — build pipeline detection works; actual builds require PlatformIO/Arduino CLI on host.
- **SPICE simulation** — rule-based validation only; no SPICE-level circuit analysis.
- **macOS daemon** — untested (expected to work but not verified).
- **Syntax checking** — clangd/pyright integration not yet wired.
- **Cloud features** — local-only by design.

---

## How to Run the Web Preview

Requires: Node.js 18+, npm 9+.

```bash
git clone <repo-url>
cd nexussim
npm install

# Option A: full mock mode
VITE_MOCK_DAEMON=true npm run dev

# Option B: connect to local daemon (requires Tauri — not yet available)
npm run dev
```

Open `http://localhost:1420` in a browser.

---

## How to Build and Run the Daemon CLI

### Linux

```bash
sudo apt-get install -y build-essential cmake ninja-build
cmake -S daemon -B daemon/build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build daemon/build --parallel 4

# Run health check
./daemon/build/nexussim_daemon --health
./daemon/build/nexussim_daemon --engines
./daemon/build/nexussim_daemon --version
```

### Windows (MSYS2 UCRT64)

Install MSYS2 from https://www.msys2.org, then from the UCRT64 shell:

```bash
pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja
cmake -S daemon -B daemon/build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build daemon/build --parallel 4

# Run from within MSYS2 shell (or add C:\msys64\ucrt64\bin to PATH)
./daemon/build/nexussim_daemon.exe --health
```

**Note:** The binary requires MSYS2 UCRT64 runtime DLLs when run outside the MSYS2
shell. Either run from the MSYS2 terminal or add `C:\msys64\ucrt64\bin` to your
system PATH.

### macOS (Expected — Untested)

```bash
# Requires: Xcode command line tools, CMake
brew install cmake ninja
cmake -S daemon -B daemon/build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build daemon/build --parallel 4
./daemon/build/nexussim_daemon --health
```

---

## How to Download Daemon Binary from GitHub Actions

1. Open the repository on GitHub.
2. Click **Actions** in the top menu.
3. Select the **NexusSim Release Build** workflow.
4. Click the most recent successful run.
5. Scroll to **Artifacts** at the bottom.
6. Download `NexusSim-alpha-daemon-windows-x64`, `NexusSim-alpha-daemon-linux-x64`,
   or `NexusSim-alpha-frontend-dist`.

---

## Running Daemon Tests

```bash
# Linux
ctest --test-dir daemon/build --output-on-failure

# Windows (from MSYS2 shell or PowerShell with UCRT64 in PATH)
$env:PATH = "C:\msys64\ucrt64\bin;$env:PATH"
ctest --test-dir daemon/build --output-on-failure
```

Expected: `100% tests passed, 0 tests failed out of 18`.

---

## Known Limitations

1. **No native desktop binary yet** — Tauri scaffolding is the next major milestone.
2. **Mock data only in web preview** — UI panels show realistic mock data, not live engine results.
3. **Windows runtime DLL dependency** — MinGW-built daemon requires MSYS2 DLLs.
4. **macOS untested** — code is portable C++20 but no CI verification yet.
5. **No hardware graph mutations** — add/remove component and wire are not daemon commands yet.
6. **No frontend test suite** — zero unit tests exist for the TypeScript layer.
7. **Unsigned binaries** — macOS Gatekeeper will block unsigned `.app` bundles; Linux AppImage unsigned.

---

## Recommended Test Projects

To exercise the daemon CLI manually:

```bash
# Create a test project
./nexussim_daemon create-project /tmp SmartRobot --json

# Open it
./nexussim_daemon open-project /tmp/SmartRobot --json

# Check runtime snapshot (empty at start)
./nexussim_daemon runtime-snapshot /tmp/SmartRobot --json

# Check network topology (empty at start)
./nexussim_daemon network-topology /tmp/SmartRobot --json

# Run validation
./nexussim_daemon validate-all /tmp/SmartRobot --json

# Check diagnostics
./nexussim_daemon diagnostics-summary /tmp/SmartRobot --json
```

---

## How to Give Feedback

- Open an issue in the GitHub repository with the label `alpha-feedback`.
- Include: platform, steps to reproduce, expected behavior, actual behavior.
- Attach daemon output with `--json` flag when reporting daemon issues.

---

## Next Major Milestones

1. Scaffold Tauri — enable native binary builds.
2. Add frontend tests — unblock CI test gate.
3. Promote `list-components`, `runtime-start` to JSON-native.
4. Add hardware graph mutation daemon commands.
5. Add macOS to CI matrix.
