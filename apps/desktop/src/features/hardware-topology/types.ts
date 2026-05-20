export type NodeCategory =
  | 'Board'
  | 'Sensor'
  | 'Actuator'
  | 'Power'
  | 'Driver'
  | 'Network'
  | 'Input'
  | 'Mechanical'
  | 'Display'
  | 'Unknown'

export type ConnectionStatus = 'ok' | 'warning' | 'error'

export interface TopologyNode {
  instanceId: string
  componentId: string
  displayName: string
  category: NodeCategory
  x: number
  y: number
  interfaces: string[]
  status: ConnectionStatus
  diagnosticCount: number
}

export interface TopologyEdge {
  id: string
  fromId: string
  toId: string
  netType: 'power' | 'ground' | 'signal'
  netName: string
  hasWarning: boolean
}
