import { useState } from 'react'
import type { CenterOfGravity, LayerId, PhysicalPlacement } from './types'

// Mock physical layout data — ready for real daemon integration.
// Physical layout JSON format will come from the C++ PhysicalLayoutEngine once
// it supports export via the daemon API.

const MOCK_PLACEMENTS: PhysicalPlacement[] = [
  // ── Base Layer ──────────────────────────────────────────────────────────────
  {
    instanceId: 'batt_1',
    displayName: 'LiPo Battery 3S',
    componentId: 'power.battery.lipo-3s',
    layer: 'base',
    x: 32, y: 55, w: 36, h: 22,
    isHeatSource: false,
    color: '#92400E',
  },
  {
    instanceId: 'bms_1',
    displayName: 'BMS 3S 10A',
    componentId: 'power.bms.generic-3s',
    layer: 'base',
    x: 2, y: 66, w: 24, h: 18,
    isHeatSource: false,
    color: '#B45309',
  },
  {
    instanceId: 'buck_1',
    displayName: 'Buck Converter 5V',
    componentId: 'power.regulator.buck',
    layer: 'base',
    x: 74, y: 55, w: 24, h: 16,
    isHeatSource: false,
    color: '#D97706',
    marker: {
      severity: 'warning',
      message: 'Buck converter is adjacent to battery.',
      suggestedFix: 'Increase spacing to at least 2 cm to reduce heat cross-coupling.',
    },
  },
  {
    instanceId: 'drv_1',
    displayName: 'L298N Motor Driver',
    componentId: 'driver.motordriver.l298n',
    layer: 'base',
    x: 36, y: 25, w: 28, h: 24,
    isHeatSource: true,
    color: '#0F766E',
    marker: {
      severity: 'warning',
      message: 'Motor driver may overheat under sustained load.',
      suggestedFix: 'Attach heatsink to L298N or add airflow above this zone.',
    },
  },
  {
    instanceId: 'motor_L',
    displayName: 'DC Motor (Left)',
    componentId: 'actuator.dcmotor.generic',
    layer: 'base',
    x: 2, y: 18, w: 16, h: 42,
    isHeatSource: false,
    color: '#831843',
  },
  {
    instanceId: 'motor_R',
    displayName: 'DC Motor (Right)',
    componentId: 'actuator.dcmotor.generic',
    layer: 'base',
    x: 82, y: 18, w: 16, h: 42,
    isHeatSource: false,
    color: '#831843',
  },
  {
    instanceId: 'wheel_L',
    displayName: 'Wheel (Left)',
    componentId: 'mechanical.wheel.generic',
    layer: 'base',
    x: 2, y: 8, w: 16, h: 8,
    isHeatSource: false,
    color: '#374151',
  },
  {
    instanceId: 'wheel_R',
    displayName: 'Wheel (Right)',
    componentId: 'mechanical.wheel.generic',
    layer: 'base',
    x: 82, y: 8, w: 16, h: 8,
    isHeatSource: false,
    color: '#374151',
  },

  // ── Middle Layer ────────────────────────────────────────────────────────────
  {
    instanceId: 'esp32_1',
    displayName: 'ESP32 DevKit',
    componentId: 'board.esp32.devkit',
    layer: 'middle',
    x: 32, y: 30, w: 36, h: 26,
    isHeatSource: false,
    color: '#1D4ED8',
  },

  // ── Front Sensor Zone ───────────────────────────────────────────────────────
  {
    instanceId: 'hcsr04_1',
    displayName: 'HC-SR04 Ultrasonic',
    componentId: 'sensor.hcsr04.generic',
    layer: 'front',
    x: 38, y: 28, w: 24, h: 20,
    direction: 'N',
    fovAngleDeg: 30,
    isHeatSource: false,
    color: '#15803D',
    marker: {
      severity: 'info',
      message: 'HC-SR04 facing forward — ensure 15 cm forward clearance.',
      suggestedFix: 'Mount flush at front of chassis with unobstructed view.',
    },
  },
  {
    instanceId: 'led_1',
    displayName: 'Status LED',
    componentId: 'output.led.generic',
    layer: 'front',
    x: 68, y: 38, w: 8, h: 10,
    isHeatSource: false,
    color: '#166534',
    marker: {
      severity: 'info',
      message: 'LED visible from front-right — verify orientation.',
    },
  },

  // ── Rear Service Zone ───────────────────────────────────────────────────────
  {
    instanceId: 'servo_1',
    displayName: 'SG90 Servo',
    componentId: 'actuator.servo.sg90',
    layer: 'rear',
    x: 42, y: 50, w: 16, h: 18,
    isHeatSource: false,
    color: '#6D28D9',
  },
]

const MOCK_COG: CenterOfGravity = {
  x: 50,
  y: 52,
  quality: 'good',
  message: 'Center of gravity is well-centered. Battery placement is within ±5% of centerline.',
}

// ── Hook ─────────────────────────────────────────────────────────────────────

export interface PhysicalLayoutState {
  placements: PhysicalPlacement[]
  cog: CenterOfGravity
  activeLayer: LayerId
  setActiveLayer: (id: LayerId) => void
}

export function usePhysicalLayout(): PhysicalLayoutState {
  const [activeLayer, setActiveLayer] = useState<LayerId>('base')

  return {
    placements: MOCK_PLACEMENTS,
    cog: MOCK_COG,
    activeLayer,
    setActiveLayer,
  }
}
