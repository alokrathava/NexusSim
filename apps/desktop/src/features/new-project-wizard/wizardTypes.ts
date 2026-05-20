export type WizardStep = 1 | 2 | 3 | 4 | 5 | 6

export type TemplateId =
  | 'blank'
  | 'esp32-led-starter'
  | 'arduino-uno-starter'
  | 'esp32-sensor-node'
  | 'ultrasonic-servo-scanner'
  | 'rc-car'
  | 'sbc-camera-robot'
  | 'wifi-iot-device'
  | 'ble-peripheral'
  | 'line-follower'
  | 'smart-home-hub'

export type TemplateCategory =
  | 'Blank'
  | 'Microcontroller'
  | 'Embedded Linux / SBC'
  | 'Robotics'
  | 'IoT Network'
  | 'Educational / Starter'
  | 'Advanced'

export type FirmwareFramework = 'platformio' | 'arduino' | 'cmake' | 'espidf' | 'none'
export type FirmwareLanguage = 'cpp' | 'python' | 'micropython'
export type SimulationProfile = 'default' | 'minimal' | 'full'
export type FirmwareOption = 'starter' | 'empty' | 'skip'
export type Difficulty = 'beginner' | 'intermediate' | 'advanced'
export type SimulationSupport = 'full' | 'partial' | 'none'

export interface HardwareConfig {
  board: string[]
  power: string[]
  actuators: string[]
  sensors: string[]
  network: string[]
  physicalPreset: string
}

export interface TemplateDefinition {
  id: TemplateId
  category: TemplateCategory
  name: string
  description: string
  hardware: string[]
  framework: FirmwareFramework
  language: FirmwareLanguage
  simulationSupport: SimulationSupport
  difficulty: Difficulty
  defaultBoard: string
  defaultHardware: Partial<HardwareConfig>
}

export const BLANK_TEMPLATE_ID: TemplateId = 'blank'

export const TEMPLATE_CATEGORIES: readonly TemplateCategory[] = [
  'Blank',
  'Microcontroller',
  'Embedded Linux / SBC',
  'Robotics',
  'IoT Network',
  'Educational / Starter',
  'Advanced',
]

export interface WizardState {
  selectedTemplate: TemplateId | null
  projectName: string
  packageId: string
  projectLocation: string
  primaryBoard: string
  firmwareFramework: FirmwareFramework
  language: FirmwareLanguage
  simulationProfile: SimulationProfile
  hardware: HardwareConfig
  firmwareOption: FirmwareOption
  createFirmwareFolder: boolean
  bindFirmwareToBoard: boolean
  initialCodeTemplate: string
  projectId: string
}

const EMPTY_HARDWARE: HardwareConfig = {
  board: [], power: [], actuators: [], sensors: [], network: [], physicalPreset: '',
}

export function normalizeHardware(partial: Partial<HardwareConfig>): HardwareConfig {
  return {
    board:         partial.board         ?? [],
    power:         partial.power         ?? [],
    actuators:     partial.actuators     ?? [],
    sensors:       partial.sensors       ?? [],
    network:       partial.network       ?? [],
    physicalPreset: partial.physicalPreset ?? '',
  }
}

export function makeDefaultWizardState(): WizardState {
  return {
    selectedTemplate: null,
    projectName: '',
    packageId: '',
    projectLocation: 'D:/Projects/NexusSim',
    primaryBoard: 'esp32-devkit',
    firmwareFramework: 'platformio',
    language: 'cpp',
    simulationProfile: 'default',
    hardware: { ...EMPTY_HARDWARE },
    firmwareOption: 'starter',
    createFirmwareFolder: true,
    bindFirmwareToBoard: true,
    initialCodeTemplate: 'empty',
    projectId: crypto.randomUUID(),
  }
}
