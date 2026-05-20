export interface SchematicPin {
  id: string
  label: string
  type: 'power' | 'ground' | 'signal'
  x: number  // stub endpoint x
  y: number  // stub endpoint y
}

export interface SchematicSymbol {
  instanceId: string
  componentId: string
  refDes: string
  name: string
  x: number
  y: number
  w: number
  h: number
  leftPins: SchematicPin[]   // power input pins (VCC, VIN, VS…)
  rightPins: SchematicPin[]  // signal / control pins
  hasGnd: boolean
  gndX: number               // bottom-center ground symbol position
  gndY: number
  status: 'ok' | 'warning' | 'error'
  diagnosticCount: number
  categoryColor: string      // SVG fill tint
}

export interface SchematicConnection {
  id: string
  netId: string
  netName: string
  fromX: number
  fromY: number
  toX: number
  toY: number
  midX: number
  midY: number
  hasWarning: boolean
}
