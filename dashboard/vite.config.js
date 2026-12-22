import { defineConfig } from 'vite';
import vue from '@vitejs/plugin-vue';

// Le site est servi sur https://senami01.github.io/vigidrive/
export default defineConfig({
  base: '/vigidrive/',
  plugins: [vue()],
});
