import { defineConfig } from 'vitepress';

export default defineConfig({
  title: 'Velox',
  description: 'Fast, lightweight desktop framework with C++20 and Vite',
  base: '/Velox/', // Default for GitHub Pages project repo
  cleanUrls: true,
  themeConfig: {
    siteTitle: 'Velox',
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
          { text: 'Frontend SDK (velox-api)', link: '/api/frontend' },
          { text: 'C++20 Backend API', link: '/api/backend' }
        ]
      }
    ],
    socialLinks: [
      { icon: 'github', link: 'https://github.com/gabriel/Velox' }
    ],
    footer: {
      message: 'Released under the MIT License.',
      copyright: 'Copyright © 2026 Velox Core Contributors'
    },
    search: {
      provider: 'local'
    }
  }
});
