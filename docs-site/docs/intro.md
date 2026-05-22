---
id: intro
title: What is NexusSim?
sidebar_label: Introduction
slug: /
---

# NexusSim

> **The local-first, plugin-powered IDE for IoT, robotics, embedded Linux, and cyber-physical systems.**

NexusSim lets developers build, wire, simulate, debug, and validate full hardware-software systems **locally, before touching real hardware**.

---

## Why NexusSim?

Hardware development today requires juggling multiple tools: circuit simulators, schematic editors, firmware IDEs, physical layout tools, and custom scripts. NexusSim unifies them into a single, local-first desktop IDE.

| Problem | NexusSim Solution |
|---|---|
| No offline hardware simulation | Full C++ simulation daemon, no cloud required |
| Electrical mistakes only found on hardware | Real-time electrical validation engine |
| Physical placement bugs discovered late | 2D physical layout engine with thermal + center-of-gravity checks |
| Code/hardware mismatch | Code-to-hardware inference engine |
| Disconnected toolchain management | Built-in PlatformIO / Arduino / CMake detection |

---

## Not SaaS. Not Cloud-First.

NexusSim is a **desktop IDE**. Projects live on your machine. The simulation engine runs locally. No account required to create, open, or simulate a project.

Cloud features (sharing, collaboration, marketplace) are planned as optional add-ons, not the core product.

---

## Android Studio-Style Workflow

NexusSim is modelled after Android Studio and IntelliJ:

- IDE shell always visible (no pre-project launcher)
- Project Explorer shows real workspace files
- Problems Panel driven by the C++ diagnostics engine
- Toolbar actions (Validate, Simulate, Build) wired to daemon
- Settings, Toolchain Manager, and Plugin Manager as side panels

---

## Architecture in One Sentence

> React UI → TypeScript adapter → Tauri Rust bridge → C++ daemon → C++ engines → local workspace files.

See [Code Mental Map](/architecture/code-mental-map) for the full diagram.

---

## Next Steps

- [Install NexusSim](/getting-started/install)
- [Create your first project](/getting-started/create-project)
- [Understand the architecture](/architecture/code-mental-map)
