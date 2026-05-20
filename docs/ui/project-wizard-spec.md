# NexusSim New Project Wizard Spec

The New Project Wizard is a 6-step modal flow that creates a new NexusSim
project folder and manifest. It is modelled after the Android Studio new
project wizard — linear steps, no SaaS sign-up, no cloud requirement.

---

## Entry Points

- Welcome screen → "New Project" button
- File menu → "New Project"

---

## Wizard Steps

### Step 1 — Select Template

**File:** `features/new-project-wizard/steps/Step1SelectTemplate.tsx`

The user selects a starting template. Templates determine the initial hardware graph, firmware framework, and suggested components.

Available templates (MVP):

| Template | Board | Use case |
|---|---|---|
| ESP32 Smart Gate | ESP32 DevKit | Ultrasonic distance gate with servo |
| ESP32 Sensor Node | ESP32 DevKit | Sensor data collection |
| Arduino LED Controller | Arduino Uno | GPIO LED / button demo |
| Raspberry Pi Robot | Raspberry Pi 4B | Linux-based mobile robot |
| Blank Project | — | Start from scratch |

---

### Step 2 — Configure Project

**File:** `features/new-project-wizard/steps/Step2ConfigureProject.tsx`

Fields:
- Project name (required, alphanumeric + spaces + hyphens)
- Project folder location (browse…)
- Project description (optional)
- Schema version (auto-filled from template, read-only)

Validation:
- Project name must not be empty.
- Folder must be a valid writable path.
- Project must not already exist at that path.

---

### Step 3 — Configure Hardware

**File:** `features/new-project-wizard/steps/Step3ConfigureHardware.tsx`

The user reviews and optionally modifies the template's initial hardware component list.

- Pre-filled based on selected template.
- User can toggle components on/off.
- Component details (pins, category) shown on hover.
- Board selection is locked to the template default in MVP.

---

### Step 4 — Configure Firmware

**File:** `features/new-project-wizard/steps/Step4ConfigureFirmware.tsx`

The user selects the firmware framework for the primary board:

| Framework | Detection | Notes |
|---|---|---|
| PlatformIO | Auto-detected | Preferred for ESP32 / Arduino |
| Arduino CLI | Auto-detected | Alternative for Arduino targets |
| CMake | Auto-detected | Linux / SBC targets |
| None | Manual | Hardware-only projects |

- Framework selection is advisory in MVP; the daemon detects the actual framework from the project folder structure.
- Build target name can be customised.

---

### Step 5 — Toolchain Check

**File:** `features/new-project-wizard/steps/Step5ToolchainCheck.tsx`

Displays the result of toolchain detection:

| Tool | Status |
|---|---|
| Git | ✅ / ❌ |
| CMake | ✅ / ❌ |
| PlatformIO | ✅ / ❌ |
| Arduino CLI | ✅ / ❌ |
| Python 3 | ✅ / ❌ |

- Missing toolchains show "Install" link (opens docs URL).
- The user can proceed without all toolchains — hardware design and simulation work without firmware build tools.
- Toolchain data is mocked in MVP (future: Tauri `which` / `where` integration).

---

### Step 6 — Summary

**File:** `features/new-project-wizard/steps/Step6Summary.tsx`

Shows a summary of all choices before creation:

- Template
- Project name and path
- Hardware components
- Firmware framework
- Toolchain status summary

Buttons:
- **Back** — return to previous step
- **Create Project** — create and open

---

## Data Model

**File:** `features/new-project-wizard/wizardTypes.ts`

```typescript
export interface WizardState {
  step: number
  template: ProjectTemplate | null
  projectName: string
  projectPath: string
  description: string
  hardwareComponents: ComponentToggle[]
  firmwareFramework: FirmwareFramework
  buildTargetName: string
}
```

State is managed in `NewProjectWizard.tsx` using `useState`. It does not persist between wizard sessions.

---

## Creation Flow

On "Create Project":
1. Call `daemonCommands.createProject(parentDir, name)`.
2. Wait for success / failure.
3. On success: call `openProject(path, name)` on the project store → transitions to `IDEShell`.
4. On failure: show inline error with the daemon error message.

---

## Constraints

- The wizard does not write any files from TypeScript. Project creation is delegated to the daemon.
- The wizard must handle the daemon being unavailable (show error, disable Create button).
- All form inputs are validated client-side before the daemon call is made.
- The wizard can be dismissed at any step without side effects.

---

## Future

- Clone from GitHub as an alternative entry (Step 1 variant).
- Import `.nxs` archive as an alternative entry.
- Save wizard selections as a user-defined template.
- Multi-board projects (select more than one MCU in Step 3).
