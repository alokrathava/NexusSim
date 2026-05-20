export type NetType = 'power' | 'ground' | 'signal'
export type WireStatus = 'ok' | 'warning' | 'error'

export interface WireRow {
  id: string
  netId: string
  netName: string
  netType: NetType
  fromInstanceId: string
  fromDisplayName: string
  fromPin: string
  toInstanceId: string
  toDisplayName: string
  toPin: string
  status: WireStatus
  warningMessage?: string
}
