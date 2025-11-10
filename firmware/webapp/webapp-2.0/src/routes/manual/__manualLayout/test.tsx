import { createFileRoute } from "@tanstack/react-router"
import { MDXProvider } from "@mdx-js/react"
import Test from "./test.mdx"

export const Route = createFileRoute("/manual/__manualLayout/test")({
  component: () => (
    <MDXProvider>
      <Test />
    </MDXProvider>
  ),
})
