import { Root, Thumb } from "@radix-ui/react-switch"
import clsx from "clsx"

export function Toggle({
  checked,
  onCheckedChange,
  title,
  className,
}: {
  checked: boolean
  onCheckedChange: (checked: boolean) => void
  title?: string
  className?: string
}) {
  return (
    <div className="transition-all duration-100 active:scale-[0.98]">
      <Root
        className={clsx(
          "relative h-12 w-full rounded-xl border border-primary",
          "data-[state=checked]:border-transparent data-[state=checked]:bg-primary",
          "cursor-pointer touch-manipulation select-none",
          className,
        )}
        checked={checked}
        onCheckedChange={onCheckedChange}
      >
        <Thumb
          className={clsx(
            "data-[state=checked]:bg-primary",
            "will-change-transform",
          )}
        />
        <div className="flex h-full w-full flex-col justify-center px-3 text-left">
          {title ? (
            <p className="text-sm text-muted-foreground">{title}</p>
          ) : null}
        </div>
      </Root>
    </div>
  )
}
