import { useState } from 'react'

export type PluginStatus = 'enabled' | 'disabled' | 'incompatible' | 'error'
export type CompatStatus = 'compatible' | 'incompatible' | 'unknown'
export type ContribType = 'component' | 'validator' | 'simulation' | 'ui'

export interface PluginContribution {
  type: ContribType
  id: string
  name: string
}

export interface Plugin {
  id: string
  name: string
  version: string
  description: string
  author: string
  status: PluginStatus
  compatibilityStatus: CompatStatus
  nexusSimVersion: string
  contributions: PluginContribution[]
  path?: string
  license: string
}

const MOCK_PLUGINS: Plugin[] = [
  {
    id: 'nexussim.core.esp32',
    name: 'ESP32 Extension Pack',
    version: '1.2.0',
    description: 'Extended component definitions and simulation rules for the ESP32 family.',
    author: 'NexusSim Team',
    status: 'enabled',
    compatibilityStatus: 'compatible',
    nexusSimVersion: '>=0.1.0',
    license: 'MIT',
    contributions: [
      { type: 'component',  id: 'esp32.s3.devkit',   name: 'ESP32-S3 DevKit' },
      { type: 'validator',  id: 'esp32.power.rule',   name: 'ESP32 Power Validator' },
      { type: 'simulation', id: 'esp32.ble.sim',      name: 'ESP32 BLE Simulator' },
    ],
  },
  {
    id: 'nexussim.community.ros2',
    name: 'ROS 2 Bridge',
    version: '0.3.1',
    description: 'Adds ROS 2 node simulation and topic visualization to the hardware graph.',
    author: 'Community',
    status: 'disabled',
    compatibilityStatus: 'compatible',
    nexusSimVersion: '>=0.1.0',
    license: 'Apache-2.0',
    contributions: [
      { type: 'simulation', id: 'ros2.node.sim',  name: 'ROS 2 Node Simulator' },
      { type: 'ui',         id: 'ros2.topic.view', name: 'Topic Visualizer' },
    ],
  },
  {
    id: 'nexussim.community.lidar',
    name: 'LiDAR Sensor Pack',
    version: '0.1.0',
    description: 'Adds LiDAR component definitions and basic point cloud simulation.',
    author: 'Community',
    status: 'disabled',
    compatibilityStatus: 'unknown',
    nexusSimVersion: '>=0.2.0',
    license: 'MIT',
    contributions: [
      { type: 'component', id: 'lidar.rplidar.a1', name: 'RPLidar A1' },
      { type: 'component', id: 'lidar.ydlidar.x4', name: 'YDLidar X4' },
    ],
  },
  {
    id: 'nexussim.legacy.old-hw',
    name: 'Legacy Hardware Pack',
    version: '0.0.5',
    description: 'Older component definitions. Incompatible with current engine API.',
    author: 'Legacy Author',
    status: 'incompatible',
    compatibilityStatus: 'incompatible',
    nexusSimVersion: '>=0.0.1 <0.0.9',
    license: 'Unknown',
    contributions: [],
  },
]

export function usePlugins() {
  const [plugins, setPlugins] = useState<Plugin[]>(MOCK_PLUGINS)
  const [selectedId, setSelectedId] = useState<string | null>(MOCK_PLUGINS[0].id)
  const [search, setSearch] = useState('')

  const selectedPlugin = plugins.find((p) => p.id === selectedId) ?? null

  const filtered = search
    ? plugins.filter(
        (p) =>
          p.name.toLowerCase().includes(search.toLowerCase()) ||
          p.author.toLowerCase().includes(search.toLowerCase()) ||
          p.id.toLowerCase().includes(search.toLowerCase()),
      )
    : plugins

  function togglePlugin(id: string) {
    setPlugins((prev) =>
      prev.map((p) =>
        p.id === id && p.compatibilityStatus !== 'incompatible'
          ? { ...p, status: p.status === 'enabled' ? 'disabled' : 'enabled' }
          : p,
      ),
    )
  }

  return {
    plugins: filtered,
    allPlugins: plugins,
    selectedId,
    setSelectedId,
    selectedPlugin,
    search,
    setSearch,
    togglePlugin,
  }
}
