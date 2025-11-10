import { createFileRoute, Link } from "@tanstack/react-router"
import { ArrowRight } from "lucide-react"

export const Route = createFileRoute("/manual/")({
  component: () => <Page />,
})

export function LinkButton({
  children,
  number,
  ...props
}: Omit<React.ComponentPropsWithoutRef<typeof Link>, "children"> & {
  children: React.ReactNode
  number: number
}) {
  return (
    <Link
      className="w-full rounded-lg border p-4 py-3 text-sm font-light"
      {...props}
    >
      <div className="flex items-center justify-between">
        <div className="flex flex-col gap-2">
          {number ? (
            <span className="text-muted-foreground">
              {number.toString().padStart(2, "0")}
            </span>
          ) : null}
          {children}
        </div>
        <ArrowRight className="size-5" strokeWidth={1} />
      </div>
    </Link>
  )
}

function Page() {
  return (
    <div className="flex h-full w-full flex-col items-center justify-center">
      <h1 className="mb-6 text-xl font-extralight">Manual</h1>
      <div className="flex w-full flex-col gap-4">
        <LinkButton to="/manual/test" number={1}>
          General
        </LinkButton>
        <LinkButton to="/manual/preset" number={2}>
          Segments
        </LinkButton>
        <LinkButton to="/manual/preset" number={3}>
          Preset-Manager
        </LinkButton>
        <LinkButton to="/manual/preset" number={4}>
          Settings
        </LinkButton>
      </div>
    </div>
  )
}
