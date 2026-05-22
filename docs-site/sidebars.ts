import type { SidebarsConfig } from '@docusaurus/plugin-content-docs'

const sidebars: SidebarsConfig = {
  docs: [
    'intro',
    {
      type: 'category',
      label: 'Getting Started',
      items: [
        'getting-started/install',
        'getting-started/first-project',
        'getting-started/create-project',
        'getting-started/basic-workflow',
      ],
    },
    {
      type: 'category',
      label: 'IDE Guide',
      items: [
        'ide/how-to-use-nexussim',
        'ide/empty-ide-state',
        'ide/graph-and-diagram-views',
        'ide/project-explorer',
        'ide/problems-panel',
        'ide/end-user-scenarios',
      ],
    },
    {
      type: 'category',
      label: 'Examples',
      items: [
        'examples/example-projects',
        'examples/raspberry-pi-camera-robot',
        'examples/jetson-orin-rover',
        'examples/iot-sensor-network',
      ],
    },
    {
      type: 'category',
      label: 'Architecture',
      items: [
        'architecture/code-mental-map',
        'architecture/daemon-ui-flow',
        'architecture/project-workspace',
      ],
    },
    {
      type: 'category',
      label: 'Developer Guide',
      items: [
        'developer/local-development',
        'developer/adding-daemon-json-command',
        'developer/mock-and-fixture-policy',
      ],
    },
    {
      type: 'category',
      label: 'Testing',
      items: [
        'testing/testing-strategy',
      ],
    },
    {
      type: 'category',
      label: 'Release',
      items: [
        'release/alpha-release',
      ],
    },
  ],
}

export default sidebars
