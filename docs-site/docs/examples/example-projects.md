---
id: example-projects
title: Example Projects
sidebar_label: Example Projects
---

# Example Projects

NexusSim example projects demonstrate typical hardware design workflows. Each example covers a real-world hardware configuration with expected validation results and simulation behavior.

---

## Available Examples

| Example | Type | Platform | Complexity |
|---|---|---|---|
| [Raspberry Pi Camera Robot](/examples/raspberry-pi-camera-robot) | Mobile robot | Raspberry Pi 5 | Medium |
| [NVIDIA Jetson Orin Rover](/examples/jetson-orin-rover) | Autonomous rover | Jetson Orin | Advanced |
| [IoT Sensor Network](/examples/iot-sensor-network) | Sensor network | ESP32 + RPi gateway | Medium |

---

## How to Use Example Projects

1. Open NexusSim.
2. Click **Open Project**.
3. Browse to the `examples/<project-name>/` folder in the NexusSim repository.
4. Select the folder.
5. NexusSim loads the example project with pre-configured hardware, physical layout, and simulation settings.

---

## What Examples Demonstrate

Each example exercises different NexusSim capabilities:

| Capability | Demonstrated By |
|---|---|
| Electrical validation (voltage mismatch) | All examples |
| Physical layout validation | Camera Robot, Rover |
| Thermal warnings | Jetson Orin Rover |
| Network topology | IoT Sensor Network, Rover |
| Runtime simulation | Camera Robot, Rover |
| Power/battery analysis | All examples |
| Multi-board system | IoT Sensor Network, Rover |

---

## Current Availability

Example project files exist in `examples/` in the repository. The project files are real NexusSim workspace data, not demo/fake data.

Some validation features depend on daemon commands that are still being upgraded to JSON-native output. Panels that depend on non-JSON commands will show a "Pending daemon JSON support" state.

---

## Creating Your Own Examples

To create an example project:

1. Create a new NexusSim project.
2. Edit the project JSON files to define hardware components, physical layout, and simulation settings.
3. Run validation: `nexussim_daemon validate-all --json --project <path>`
4. Fix validation errors.
5. Save the project folder to `examples/` in the repository.

Examples submitted to the repository must:
- Be real project files, not hardcoded demo data.
- Have all required JSON files present.
- Pass schema validation.
- Include at least one non-trivial validation result to demonstrate the engine.
