import React from 'react';
import ComponentCreator from '@docusaurus/ComponentCreator';

export default [
  {
    path: '/',
    component: ComponentCreator('/', 'c7a'),
    routes: [
      {
        path: '/',
        component: ComponentCreator('/', 'ae2'),
        routes: [
          {
            path: '/',
            component: ComponentCreator('/', '0f1'),
            routes: [
              {
                path: '/architecture/code-mental-map',
                component: ComponentCreator('/architecture/code-mental-map', '85e'),
                exact: true,
                sidebar: "docs"
              },
              {
                path: '/architecture/daemon-ui-flow',
                component: ComponentCreator('/architecture/daemon-ui-flow', 'ce9'),
                exact: true,
                sidebar: "docs"
              },
              {
                path: '/architecture/project-workspace',
                component: ComponentCreator('/architecture/project-workspace', 'a80'),
                exact: true,
                sidebar: "docs"
              },
              {
                path: '/developer/adding-daemon-json-command',
                component: ComponentCreator('/developer/adding-daemon-json-command', '135'),
                exact: true,
                sidebar: "docs"
              },
              {
                path: '/developer/local-development',
                component: ComponentCreator('/developer/local-development', '57b'),
                exact: true,
                sidebar: "docs"
              },
              {
                path: '/developer/mock-and-fixture-policy',
                component: ComponentCreator('/developer/mock-and-fixture-policy', 'bd5'),
                exact: true,
                sidebar: "docs"
              },
              {
                path: '/examples/example-projects',
                component: ComponentCreator('/examples/example-projects', 'b66'),
                exact: true,
                sidebar: "docs"
              },
              {
                path: '/examples/iot-sensor-network',
                component: ComponentCreator('/examples/iot-sensor-network', 'd78'),
                exact: true,
                sidebar: "docs"
              },
              {
                path: '/examples/jetson-orin-rover',
                component: ComponentCreator('/examples/jetson-orin-rover', 'e95'),
                exact: true,
                sidebar: "docs"
              },
              {
                path: '/examples/raspberry-pi-camera-robot',
                component: ComponentCreator('/examples/raspberry-pi-camera-robot', 'f12'),
                exact: true,
                sidebar: "docs"
              },
              {
                path: '/getting-started/basic-workflow',
                component: ComponentCreator('/getting-started/basic-workflow', 'd6f'),
                exact: true,
                sidebar: "docs"
              },
              {
                path: '/getting-started/create-project',
                component: ComponentCreator('/getting-started/create-project', '654'),
                exact: true,
                sidebar: "docs"
              },
              {
                path: '/getting-started/first-project',
                component: ComponentCreator('/getting-started/first-project', '575'),
                exact: true,
                sidebar: "docs"
              },
              {
                path: '/getting-started/install',
                component: ComponentCreator('/getting-started/install', '585'),
                exact: true,
                sidebar: "docs"
              },
              {
                path: '/ide/empty-ide-state',
                component: ComponentCreator('/ide/empty-ide-state', '72a'),
                exact: true,
                sidebar: "docs"
              },
              {
                path: '/ide/end-user-scenarios',
                component: ComponentCreator('/ide/end-user-scenarios', '0f7'),
                exact: true,
                sidebar: "docs"
              },
              {
                path: '/ide/graph-and-diagram-views',
                component: ComponentCreator('/ide/graph-and-diagram-views', 'f40'),
                exact: true,
                sidebar: "docs"
              },
              {
                path: '/ide/how-to-use-nexussim',
                component: ComponentCreator('/ide/how-to-use-nexussim', '69d'),
                exact: true,
                sidebar: "docs"
              },
              {
                path: '/ide/problems-panel',
                component: ComponentCreator('/ide/problems-panel', 'd3b'),
                exact: true,
                sidebar: "docs"
              },
              {
                path: '/ide/project-explorer',
                component: ComponentCreator('/ide/project-explorer', '590'),
                exact: true,
                sidebar: "docs"
              },
              {
                path: '/release/alpha-release',
                component: ComponentCreator('/release/alpha-release', '494'),
                exact: true,
                sidebar: "docs"
              },
              {
                path: '/testing/testing-strategy',
                component: ComponentCreator('/testing/testing-strategy', 'cbc'),
                exact: true,
                sidebar: "docs"
              },
              {
                path: '/',
                component: ComponentCreator('/', '7da'),
                exact: true,
                sidebar: "docs"
              }
            ]
          }
        ]
      }
    ]
  },
  {
    path: '*',
    component: ComponentCreator('*'),
  },
];
