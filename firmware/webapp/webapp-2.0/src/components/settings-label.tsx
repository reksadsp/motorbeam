import { ChevronRight } from "lucide-react"
import { cn } from "@/lib/utils"

import Sheet from "@/components/sheet"

export function SettingsLabel({
  label,
  className,
  children,
}: {
  label: string
  className?: string
  children?: React.ReactNode
}) {
  return (
    <div
      className={cn(
        "flex items-center justify-center text-sm font-medium uppercase text-muted-foreground",
        className,
      )}
    >
      {children ? (
        <Sheet
          // title={`${label} Settings`}
          trigger={
            <div className="relative !uppercase">
              {label}
              <ChevronRight
                className="absolute -right-5 top-1/2 size-4 -translate-y-1/2 text-muted-foreground/60"
                strokeWidth={3}
              />
            </div>
          }
        >
          {children}
        </Sheet>
      ) : (
        <div className="relative">{label}</div>
      )}
    </div>
  )
}
