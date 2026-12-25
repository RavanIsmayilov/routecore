import { fileURLToPath } from 'node:url'
import tailwindcss from '@tailwindcss/vite'
import react from '@vitejs/plugin-react'
import { defineConfig } from 'vitest/config'

const fromRoot = (path: string) => fileURLToPath(new URL(path, import.meta.url))

export default defineConfig({
  plugins: [react(), tailwindcss()],
  resolve: { alias: { '@': fromRoot('./src') } },
  worker: { format: 'es' },
  build: { chunkSizeWarningLimit: 1200 },
  server: {
    fs: { allow: [fromRoot('..')] },
    proxy: { '/api': 'http://127.0.0.1:8080' },
  },
})
