import { defineConfig } from 'vite';
import vue from '@vitejs/plugin-vue';

export default defineConfig({
  clearScreen: false,
  plugins: [vue()],
  server: {
    port: 5173,
    strictPort: true,
    watch: {
      ignored: ['**/build/**', '**/src-cpp/**', '**/.git/**']
    }
  },
  build: {
    outDir: 'dist',
    emptyOutDir: true,
  }
});
