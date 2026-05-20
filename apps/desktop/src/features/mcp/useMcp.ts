import { useState, useCallback } from 'react'

export type McpSafetyLevel = 'read-only' | 'mutating' | 'restricted'
export type McpCategory = 'project' | 'simulation' | 'diagnostics' | 'registry' | 'ai'
export type McpCallStatus = 'idle' | 'calling' | 'success' | 'error'

export interface McpTool {
  name: string
  description: string
  category: McpCategory
  safetyLevel: McpSafetyLevel
  callCount: number
}

export interface McpResource {
  uri: string
  name: string
  description: string
  contentType: 'application/json' | 'text/plain'
}

const MOCK_TOOLS: McpTool[] = [
  {
    name: 'getProjectMetadata',
    description: 'Returns project name, version, component count, and open issue count.',
    category: 'project',
    safetyLevel: 'read-only',
    callCount: 12,
  },
  {
    name: 'getDiagnosticsSummary',
    description: 'Returns all current problems with severity, category, and suggested fixes.',
    category: 'diagnostics',
    safetyLevel: 'read-only',
    callCount: 7,
  },
  {
    name: 'listComponents',
    description: 'Returns all hardware component instances in the project graph.',
    category: 'registry',
    safetyLevel: 'read-only',
    callCount: 3,
  },
  {
    name: 'getHardwareGraph',
    description: 'Returns the full hardware graph JSON including nodes and connections.',
    category: 'project',
    safetyLevel: 'read-only',
    callCount: 5,
  },
  {
    name: 'getSimulationState',
    description: 'Returns the current simulation runtime state snapshot (GPIO, sensors, actuators).',
    category: 'simulation',
    safetyLevel: 'read-only',
    callCount: 0,
  },
  {
    name: 'callDaemonTool',
    description: 'Invoke a named daemon tool with JSON input. Restricted to pre-approved tool list.',
    category: 'ai',
    safetyLevel: 'restricted',
    callCount: 2,
  },
]

const MOCK_RESOURCES: McpResource[] = [
  {
    uri: 'nexussim://project/metadata',
    name: 'Project Metadata',
    description: 'Current project name, id, version, created/updated dates.',
    contentType: 'application/json',
  },
  {
    uri: 'nexussim://project/hardware-graph',
    name: 'Hardware Graph',
    description: 'Full hardware graph with all nodes and connections.',
    contentType: 'application/json',
  },
  {
    uri: 'nexussim://diagnostics/summary',
    name: 'Diagnostics Summary',
    description: 'All current problems aggregated and structured.',
    contentType: 'application/json',
  },
  {
    uri: 'nexussim://components/list',
    name: 'Component List',
    description: 'All registered hardware component definitions.',
    contentType: 'application/json',
  },
  {
    uri: 'nexussim://simulation/state',
    name: 'Simulation State',
    description: 'Current GPIO, PWM, and sensor values.',
    contentType: 'application/json',
  },
  {
    uri: 'nexussim://network/topology',
    name: 'Network Topology',
    description: 'Virtual network nodes and their connections.',
    contentType: 'application/json',
  },
]

const MOCK_RESULTS: Record<string, object> = {
  getProjectMetadata: {
    name: 'ESP32 Smart Distance Gate',
    version: '0.1.0',
    components: 8,
    openProblems: 3,
  },
  getDiagnosticsSummary: {
    total: 3,
    errors: 0,
    warnings: 2,
    infos: 1,
  },
  listComponents: {
    count: 8,
    components: ['ESP32', 'HC-SR04', 'SG90 Servo', 'LED', 'Button', 'Battery', 'Buck Converter', 'Chassis'],
  },
  getHardwareGraph: {
    nodes: 8,
    connections: 7,
    hasCycles: false,
    validationStatus: 'warning',
  },
  getSimulationState: {
    running: false,
    uptimeMs: 0,
    gpio: {},
    sensors: {},
  },
}

export function useMcp() {
  const [tools] = useState<McpTool[]>(MOCK_TOOLS)
  const [resources] = useState<McpResource[]>(MOCK_RESOURCES)
  const [selectedTool, setSelectedTool] = useState<string | null>(null)
  const [callStatus, setCallStatus] = useState<McpCallStatus>('idle')
  const [callResult, setCallResult] = useState<string | null>(null)
  const [safetyPolicy] = useState({
    pathTraversalBlocked: true,
    commandExecutionBlocked: true,
    allowedCategories: ['project', 'simulation', 'diagnostics', 'registry'] as McpCategory[],
  })

  const callTool = useCallback(
    async (name: string) => {
      const tool = tools.find((t) => t.name === name)
      if (!tool) return
      if (tool.safetyLevel === 'restricted') {
        setCallResult('{"error": "Tool is restricted. Cannot be called directly from the MCP panel."}')
        setCallStatus('error')
        return
      }

      setCallStatus('calling')
      setCallResult(null)

      await new Promise<void>((r) => setTimeout(r, 600))

      const result = MOCK_RESULTS[name] ?? { status: 'ok' }
      setCallResult(JSON.stringify(result, null, 2))
      setCallStatus('success')
    },
    [tools],
  )

  return {
    tools,
    resources,
    selectedTool,
    setSelectedTool,
    callStatus,
    callResult,
    safetyPolicy,
    callTool,
  }
}
