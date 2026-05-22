import { themes as prismThemes } from 'prism-react-renderer'
import type { Config } from '@docusaurus/types'
import type * as Preset from '@docusaurus/preset-classic'

const config: Config = {
  title: 'NexusSim',
  tagline: 'Local-first, plugin-powered IDE for IoT, robotics, and embedded systems',
  favicon: 'img/favicon.ico',

  url: 'https://nexussim.io',
  baseUrl: '/',

  organizationName: 'nexussim',
  projectName: 'nexussim',

  onBrokenLinks: 'warn',

  markdown: {
    hooks: {
      onBrokenMarkdownLinks: 'warn',
    },
  },

  i18n: {
    defaultLocale: 'en',
    locales: ['en'],
  },

  presets: [
    [
      'classic',
      {
        docs: {
          sidebarPath: './sidebars.ts',
          routeBasePath: '/',
          editUrl: 'https://github.com/nexussim/nexussim/tree/master/docs-site/',
          remarkPlugins: [],
        },
        blog: false,
        theme: {
          customCss: './src/css/custom.css',
        },
      } satisfies Preset.Options,
    ],
  ],

  themeConfig: {
    colorMode: {
      defaultMode: 'dark',
      disableSwitch: false,
      respectPrefersColorScheme: true,
    },
    navbar: {
      title: 'NexusSim',
      items: [
        { type: 'docSidebar', sidebarId: 'docs', position: 'left', label: 'Docs' },
        { to: '/architecture/code-mental-map', label: 'Architecture', position: 'left' },
        { to: '/developer/local-development', label: 'Developer Guide', position: 'left' },
        {
          href: 'https://github.com/nexussim/nexussim',
          label: 'GitHub',
          position: 'right',
        },
      ],
    },
    footer: {
      style: 'dark',
      links: [
        {
          title: 'Docs',
          items: [
            { label: 'Getting Started', to: '/getting-started/install' },
            { label: 'Architecture', to: '/architecture/code-mental-map' },
            { label: 'Developer Guide', to: '/developer/local-development' },
          ],
        },
        {
          title: 'More',
          items: [
            { label: 'GitHub', href: 'https://github.com/nexussim/nexussim' },
          ],
        },
      ],
      copyright: `Copyright © ${new Date().getFullYear()} NexusSim. Built with Docusaurus.`,
    },
    prism: {
      theme: prismThemes.github,
      darkTheme: prismThemes.dracula,
      additionalLanguages: ['bash', 'json', 'rust', 'cpp'],
    },
  } satisfies Preset.ThemeConfig,
}

export default config
