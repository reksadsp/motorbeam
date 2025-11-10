import { createFileRoute, Link } from "@tanstack/react-router"
import { Library, LucideIcon, Plus, Zap } from "lucide-react"

export const Route = createFileRoute("/")({
  component: HomeComponent,
})

export function LinkButton({
  Icon,
  children,
  ...props
}: Omit<React.ComponentPropsWithoutRef<typeof Link>, "children"> & {
  Icon?: LucideIcon
  children: React.ReactNode
}) {
  return (
    <Link
      className="w-full rounded-lg border p-4 py-6 text-sm font-light"
      {...props}
    >
      <div className="flex items-center gap-2">
        {Icon ? <Icon className="size-5" strokeWidth={1} /> : null}
        {children}
      </div>
    </Link>
  )
}

function HomeComponent() {
  return (
    <div className="flex h-[85vh] w-full flex-col place-items-center justify-center gap-5 px-6">
      <LinkButton to="/preset" Icon={Zap}>
        Current Preset
      </LinkButton>
      <LinkButton to="/preset/new" Icon={Plus}>
        New Preset
      </LinkButton>
      <LinkButton to="/preset-manager" Icon={Library}>
        Library
      </LinkButton>
    </div>
  )
}
