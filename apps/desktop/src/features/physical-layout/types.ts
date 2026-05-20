export type LayerId = 'base' | 'middle' | 'upper' | 'front' | 'rear' | 'sides'

export type Direction = 'N' | 'S' | 'E' | 'W'

export interface ValidationMarker {
  severity: 'error' | 'warning' | 'info'
  message: string
  suggestedFix?: string
}

export interface PhysicalPlacement {
  instanceId: string
  displayName: string
  componentId: string
  layer: LayerId
  // 0–100 percentage of layer canvas dimensions
  x: number
  y: number
  w: number
  h: number
  direction?: Direction
  fovAngleDeg?: number   // sensor FOV cone width in degrees
  isHeatSource?: boolean
  color: string
  marker?: ValidationMarker
}

export interface PhysicalLayerDef {
  id: LayerId
  label: string
  description: string
}

export interface CenterOfGravity {
  x: number  // 0–100
  y: number  // 0–100
  quality: 'good' | 'warning' | 'error'
  message: string
}

export const LAYERS: PhysicalLayerDef[] = [
  { id: 'base',   label: 'Base',   description: 'Bottom layer — wheels, motors, battery, BMS, power distribution' },
  { id: 'middle', label: 'Middle', description: 'Mid layer — MCU board, expansion, wiring hub, buck converters' },
  { id: 'upper',  label: 'Upper',  description: 'Top layer — SBC, AI board, heatsink, cooling fan' },
  { id: 'front',  label: 'Front',  description: 'Front sensor zone — ultrasonic, camera, LiDAR, bumper, LEDs' },
  { id: 'rear',   label: 'Rear',   description: 'Rear service zone — charging port, debug port, power switch' },
  { id: 'sides',  label: 'Sides',  description: 'Side zones — IR sensors, encoders, ventilation' },
]
