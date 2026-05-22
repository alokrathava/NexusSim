import type { SidebarsConfig } from '@docusaurus/plugin-content-docs'

const sidebars: SidebarsConfig = {
  docs: [
    'intro',
    {
      type: 'category',
      label: 'Getting Started',
      items: [
        'getting-started/install',
        'getting-started/create-project',
      ],
    },
    {
      type: 'category',
      label: 'IDE Guide',
      items: [
        'ide/empty-ide-state',
        'ide/project-explorer',
        'ide/problems-panel',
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
