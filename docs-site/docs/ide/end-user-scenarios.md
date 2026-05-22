---
id: end-user-scenarios
title: End-User Scenarios
sidebar_label: End-User Scenarios
---

# End-User Scenarios

This guide covers common NexusSim workflows with step-by-step instructions for each scenario.

---

## Create a New Project

**User goal:** Start a new hardware project from scratch.

**Steps:**
1. Open NexusSim.
2. Click **New Project** in the empty IDE state (or `Ctrl+Shift+N`).
3. Fill in the 6-step wizard: name, location, type, platform, components, review.
4. Click **Create Project**.

**What you see:** IDE loads the project. Project Explorer shows the workspace structure. Status bar shows the project name.

**If something fails:** Check that the selected folder location exists and is writable. The wizard reports errors inline.

**What to do next:** Add components, run validation, open diagram views.

---

## Open an Existing Project

**User goal:** Resume work on a previously created project.

**Steps:**
1. Click **Open Project** in the empty IDE state (or `Ctrl+O`).
2. Browse to the folder that contains `nexus.project.json`.
3. Select the folder.

**What you see:** The IDE loads the project and all panels populate with project data.

**If the folder is invalid:** An error appears. The folder must contain `nexus.project.json`.

---

## Inspect Project Files

**User goal:** See and read project workspace files.

**Steps:**
1. Open the **Project Explorer** panel (folder icon in Activity Bar).
2. The tree shows all project files.
3. Click any file to open it in the text editor.

**Key files:**
- `nexus.project.json` — project manifest
- `hardware/topology.json` — hardware connections
- `hardware/schematic.json` — circuit schematic
- `physical/physical-layout.json` — physical arrangement

**Available now.**

---

## Review Hardware Topology

**User goal:** See the high-level component graph for the project.

**Steps:**
1. With a project open, open the **Hardware Topology** editor.
2. View the SVG node graph showing boards, sensors, actuators, and connections.
3. Pan with mouse drag; zoom with scroll wheel or buttons.

**What you see:** Component nodes connected by net edges. Validation markers if problems exist.

**Pending:** Editing components via drag-and-drop requires hardware graph mutation via daemon (not yet implemented).

---

## Review Wiring Diagram

**User goal:** See the practical pin-to-pin connection table.

**Steps:**
1. Open the **Wiring Diagram** editor.
2. View nets grouped by name with all connected pins listed.

**What you see:** Table of net names with component pins. Voltage mismatch markers where electrical validation found issues.

**Partially available.**

---

## Review Schematic Diagram

**User goal:** View the engineering-style circuit schematic.

**Steps:**
1. Open the **Schematic Diagram** editor.
2. Use Net Labels toggle to show/hide net names.
3. Use zoom controls or fit button to navigate.

**What you see:** IC symbols with pin labels, VCC/GND rails, bezier wire routing.

**Note:** Export buttons (PDF/SVG/PNG/BOM) are shown but disabled — **pending daemon implementation.**

---

## Review Physical Layout

**User goal:** Check how components are physically arranged in the device.

**Steps:**
1. Open the **Physical Layout** editor.
2. Select a layer (Base, Power, Control, Compute, Peripherals, External).
3. Review placement validation markers.

**What you see:** Component placement in 2D view. FOV cones for sensors. Center-of-gravity indicator. Validation markers for placement issues (battery too high, sensor blocked, thermal clearance, etc.).

**Available now.**

---

## Check Toolchains

**User goal:** Verify that required development tools are installed.

**Steps:**
1. Open **Settings** (gear icon in Activity Bar, or `Ctrl+,`).
2. Go to the **Toolchains** section.
3. View detection results for Git, CMake, Python, PlatformIO, Arduino CLI, GCC, Clang.

**What you see:** Each tool shows as Available (with version) or Not Found.

**Available now.** Detection uses real `detect_toolchains` Tauri command.

---

## Check Problems / Errors

**User goal:** Find and fix hardware, electrical, or physical issues.

**Steps:**
1. Open the **Problems Panel** (bottom tab).
2. Filter by severity (Error / Warning / Info / Hint).
3. Filter by category (electrical, thermal, physical, network, firmware).
4. Search problems by keyword.
5. Click a problem to see the full suggested fix.

**What you see:** Problems from all C++ engines with severity, category, message, reason, and suggested fix.

**Available now.** Powered by daemon `diagnostics --json`.

---

## Review Runtime Simulation

**User goal:** Run the virtual hardware simulation and observe component state.

**Steps:**
1. With a project open, open the **Runtime Simulation** editor.
2. Click **Start** to begin simulation.
3. View component state cards (GPIO, servo angle, sensor readings, LED states).
4. Use sensor injection controls to simulate input values.
5. Click **Pause** or **Reset** as needed.

**Available now.** Powered by daemon `runtime-snapshot --json`.

---

## Review Network Topology

**User goal:** See the virtual communication graph for the project.

**Steps:**
1. Open the **Network Topology** editor.
2. View the tree of networks and connected devices.
3. Use the path resolver to check connectivity between two devices.

**Available now.** Powered by daemon `network-topology --json`.

---

## Work with Firmware Files

**User goal:** Inspect firmware source files and understand their hardware bindings.

**Steps:**
1. Open the **Firmware Editor**.
2. The editor shows detected firmware files from the project's `firmware/` directory.
3. Select a file to view it with syntax highlighting and gutter markers.
4. Gutter markers highlight lines where code references hardware pins or components.

**Partially available.** File reading and display work. Build via daemon is experimental.

---

## Understand Pending Daemon JSON Support

Some panels may show a message like:

> "Component registry unavailable. Check that the NexusSim daemon is running."

or

> "Pending daemon JSON support."

**What this means:** The daemon command that feeds this panel does not yet emit structured JSON output. The UI shows an honest error state rather than fake data.

**What to do:** These panels will show real data as the daemon commands are upgraded to JSON-native output. No action required from the user.

---

## Use Example Projects

NexusSim ships with example project configurations in the `examples/` folder of the repository.

To use an example:
1. Open NexusSim.
2. Click **Open Project**.
3. Browse to `examples/<project-name>/`.
4. Open the project.

Examples demonstrate typical workflows: ESP32 smart gate, robot rover, IoT sensor network.

See [Example Projects](/examples/example-projects) for full guides.

---

## Prepare for Export/Import

**Export a project:**

1. Export is available via the daemon CLI: `nexussim_daemon export-project --project <path> --output <archive.nxs>`
2. UI export button is **pending implementation**.

**Import a project:**

1. Import is available via the daemon CLI: `nexussim_daemon import-project --archive <archive.nxs> --dest <folder>`
2. UI import button is **pending implementation**.

---

## Report Feedback During Alpha

During internal alpha:
- Use the Problems Panel to capture validation issues.
- Export diagnostics via daemon CLI: `nexussim_daemon export-diagnostics --project <path> --output diagnostics.json`
- Include the diagnostics JSON in bug reports.
- Report issues at the project repository.
