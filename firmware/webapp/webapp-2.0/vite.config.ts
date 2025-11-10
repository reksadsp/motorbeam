import { defineConfig } from "vite"
import react from "@vitejs/plugin-react"
import { TanStackRouterVite } from "@tanstack/router-plugin/vite"
import tsconfigPaths from "vite-tsconfig-paths"
import mdx from "@mdx-js/rollup"
import rehypeSlug from "rehype-slug"

// https://vitejs.dev/config/
export default defineConfig({
  plugins: [
    TanStackRouterVite({}),
    react(),
    tsconfigPaths(),
    // {
    //   name: "markdown-loader",
    //   transform(code, id) {
    //     if (id.slice(-3) === ".md") {
    //       return `export default ${JSON.stringify(code)};`
    //     }
    //   },
    // },
    mdx({
      rehypePlugins: [rehypeSlug],
    }),
  ],
})
