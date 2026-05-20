# NexusSim UI MVP Screen Map

This document maps every screen and panel in the NexusSim MVP to its
implementation file, data source, and current status.

---

## Top-Level Screens

| Screen | Condition | File | Status |
|---|---|---|---|
| **Welcome Screen** | No active project | `features/welcome/WelcomeScreen.tsx` | ✅ Implemented |
| **IDE Shell** | Active project open | `app/IDEShell.tsx` | ✅ Implemented |
| **New Project Wizard** | User triggers "New Project" | `features/new-project-wizard/NewProjectWizard.tsx` | ✅ Implemented |
| **Settings Dialog** | Settings activity clicked | `features/settings/SettingsDialog.tsx` | ✅ Implemented |

---

## Welcome Screen Panels

| Panel | File | Data source | Status |
|---|---|---|---|
| Project actions (New / Open / Import / Clone) | `WelcomeScreen.tsx` | Local; Tauri dialog future | ✅ |
| Recent projects list | `WelcomeScreen.tsx` | `useProjectStore` (mock) | ✅ |
| Engine stack status | `WelcomeScreen.tsx` | `daemonHealth()` / `daemonEngines()` | ✅ |
| Toolchain status | `WelcomeScreen.tsx` | Mock (Tauri detection future) | 🔶 Mock |
| Get started links | `WelcomeScreen.tsx` | Static | ✅ |

---

## IDE Shell Layout Panels

| Panel | File | Data source | Status |
|---|---|---|---|
| Menu bar | `components/layout/MenuBar.tsx` | UI store actions | ✅ |
| Toolbar | `components/layout/Toolbar.tsx` | `useIDEActions`, UI store | ✅ |
| Activity bar | `components/layout/ActivityBar.tsx` | UI store + diagnostic counts | ✅ |
| Left panel (host) | `components/layout/LeftPanel.tsx` | Delegates to activity panels | ✅ |
| Editor area + tab bar | `components/layout/EditorArea.tsx` | UI store (tab state) | ✅ |
| Inspector panel | `components/layout/InspectorPanel.tsx` | Placeholder | 🔶 Placeholder |
| Bottom panel | `components/layout/BottomPanel.tsx` | Delegates to bottom tabs | ✅ |
| Status bar | `components/layout/StatusBar.tsx` | UI store (live) | ✅ |

---

## Left Panel Activities

| Activity | Panel component | Status |
|---|---|---|
| Project Explorer | `features/project/ProjectPanel.tsx` | ✅ (mock file tree) |
| Component Library | `features/component-library/ComponentLibraryPanel.tsx` | ✅ (25 mock components) |
| Hardware Views | Quick-link panel → editor tabs | ✅ |
| Firmware | Quick-link panel → editor tabs | ✅ |
| Runtime | Quick-link panel → editor tabs | ✅ |
| Network | `features/network-topology/NetworkTopologyPanel.tsx` | ✅ |
| Problems | `features/problems/ProblemsPanel.tsx` | ✅ |
| Plugins | `features/plugins/PluginManagerPanel.tsx` | ✅ |
| MCP / AI Agent | `features/mcp/McpPanel.tsx` | ✅ |

---

## Editor Area Tabs

| Tab | Component | Daemon data wired | Status |
|---|---|---|---|
| Hardware Topology | `HardwareTopologyEditor` | list-electrical-components, list-nets, validate-electrical | ✅ |
| Wiring Diagram | `WiringDiagramEditor` | list-nets, validate-electrical | ✅ |
| Schematic | `SchematicEditor` | Mock IC symbols + nets | 🔶 Mock |
| Physical Layout | `PhysicalLayoutEditor` | Mock placements + validation markers | 🔶 Mock |
| Power Analysis | `PowerAnalysisEditor` | analyze-power, power-report | ✅ |
| Firmware | `FirmwareEditor` | detect-firmware, firmware-targets | ✅ |
| Runtime Simulation | `RuntimeSimulationEditor` | runtime-start, runtime-snapshot | ✅ |
| Network Topology | `NetworkTopologyEditor` | network-topology, validate-network, network-path | ✅ |
| Diagnostics | Placeholder | — | 🔶 Placeholder |

---

## Bottom Panel Tabs

| Tab | Component | Status |
|---|---|---|
| Problems | `ProblemsPanel` | ✅ (daemon + mock) |
| Build | Placeholder text | 🔶 Placeholder |
| Terminal | Mock terminal log | 🔶 Mock |
| Runtime Events | Placeholder text | 🔶 Placeholder |
| Daemon Logs | Mock structured log | 🔶 Mock |
| Git | `GitPanel` | ✅ (mock; Tauri integration future) |

---

## New Project Wizard Steps

| Step | Component | Status |
|---|---|---|
| 1. Select Template | `steps/Step1SelectTemplate.tsx` | ✅ |
| 2. Configure Project | `steps/Step2ConfigureProject.tsx` | ✅ |
| 3. Configure Hardware | `steps/Step3ConfigureHardware.tsx` | ✅ |
| 4. Configure Firmware | `steps/Step4ConfigureFirmware.tsx` | ✅ |
| 5. Toolchain Check | `steps/Step5ToolchainCheck.tsx` | ✅ (mock) |
| 6. Summary | `steps/Step6Summary.tsx` | ✅ |

---

## Status Legend

| Symbol | Meaning |
|---|---|
| ✅ | Implemented and data-wired (live or mock via adapter) |
| 🔶 | Placeholder or mock-only; daemon wiring not yet done |
| ❌ | Not yet started |
