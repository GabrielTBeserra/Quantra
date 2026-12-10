import { defineConfig } from 'vitepress';

export default defineConfig({
  title: 'Quantra',
  description: 'Fast, lightweight desktop framework with C++20 and Vite',
  base: '/Quantra/', // Default for GitHub Pages project repo
  cleanUrls: true,
  head: [
    ['link', { rel: 'icon', type: 'image/svg+xml', href: '/Quantra/logo.svg' }]
  ],
  themeConfig: {
    logo: '/logo.svg',
    siteTitle: 'Quantra',
    nav: [
      { text: 'Guide', link: '/guide/getting-started' },
      { text: 'API Reference', link: '/api/frontend' },
      { text: 'Architecture', link: '/guide/architecture' }
    ],
    sidebar: [
      {
        text: 'Introduction',
        items: [
          { text: 'Getting Started', link: '/guide/getting-started' },
          { text: 'Architecture & Benchmarks', link: '/guide/architecture' },
          { text: 'Configuration Reference', link: '/guide/configuration' },
          { text: 'Packaging & Distribution', link: '/guide/packaging' }
        ]
      },
      {
        text: 'API Reference',
        items: [
          { text: 'Frontend SDK (quantra-api)', link: '/api/frontend' },
          { text: 'C++20 Backend API', link: '/api/backend' }
        ]
      }
    ],
    socialLinks: [
      { icon: 'github', link: 'https://github.com/GabrielTBeserra/Quantra' }
    ],
    footer: {
      message: 'Released under the MIT License.',
      copyright: 'Copyright © 2026 Quantra Core Contributors'
    },
    search: {
      provider: 'local'
    }
  }
});
