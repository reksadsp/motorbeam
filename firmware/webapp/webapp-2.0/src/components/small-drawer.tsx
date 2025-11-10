import { cn } from "@/lib/utils"
import { useMeasure } from "@uidotdev/usehooks"
import { cva } from "class-variance-authority"
import { AnimatePresence, motion } from "framer-motion"
import { LucideIcon, X } from "lucide-react"
import React, { useMemo, useRef } from "react"
import { Drawer } from "vaul"

const buttonVariants = cva(
  "focus-visible:shadow-focus-ring-button flex h-10 w-full items-center gap-[15px] rounded-[16px] bg-[#ff0000] px-4 text-[17px] font-semibold text-[#222222] transition-transform focus:scale-95 active:scale-95 md:font-medium disabled:opacity-50 disabled:cursor-not-allowed",
  {
    variants: {
      variant: {
        warning:
          "bg-yellow-100 text-yellow-400 dark:bg-yellow-200 dark:text-yellow-600",
        primary: "bg-[#F7F8F9] text-[#222222]",
        secondary: "bg-primary text-sm text-muted-foreground",
        danger: "bg-red-100 text-red-400 dark:bg-red-200 dark:text-red-600",
        ghost: "bg-transparent text-foreground",
        outline: "bg-transparent text-foreground border border-foreground",
      },
    },
    defaultVariants: {
      variant: "primary",
    },
  },
)
type buttonVariant =
  | "warning"
  | "primary"
  | "secondary"
  | "danger"
  | "ghost"
  | "outline"

export function SmallDrawerButton({
  children,
  onClick,
  Icon,
  className,
  disabled = false,
  variant = "secondary",
  autoFocus = false,
}: {
  children: React.ReactNode
  onClick: () => void
  Icon?: LucideIcon
  className?: string
  variant?: buttonVariant
  disabled?: boolean
  autoFocus?: boolean
}) {
  return (
    <button
      type="button"
      data-vaul-no-drag=""
      className={cn(buttonVariants({ variant }), className)}
      onClick={onClick}
      disabled={disabled}
      autoFocus={autoFocus}
    >
      {Icon ? <Icon className="h-4 w-4" /> : null}
      {children}
    </button>
  )
}

function SmallDrawerContent({
  title,
  subtitle,
  children,
}: {
  title: string
  subtitle?: string
  children: React.ReactNode
}) {
  return (
    <div className="flex flex-col">
      <header className="mb-4 flex h-[72px] flex-col justify-center border-b">
        <h2 className="text-[19px] font-semibold md:font-medium">{title}</h2>
        {subtitle ? (
          <p className="text-sm text-muted-foreground">{subtitle}</p>
        ) : null}
      </header>
      <div className="flex max-h-[calc(60vh-100px)] flex-col gap-4 overflow-y-auto">
        {children}
      </div>
    </div>
  )
}

export function SmallDrawer({
  trigger,
  title,
  subtitle,
  children,
  onOpenChange,
  open,
}: {
  trigger: React.ReactNode
  title: string
  subtitle?: string
  children: React.ReactNode
  onOpenChange?: (open: boolean) => void
  open?: boolean
}) {
  const view = "open"
  const [elementRef, bounds] = useMeasure()

  const previousHeightRef = useRef<number | null>(null)
  const opacityDuration = useMemo(() => {
    const currentHeight = bounds.height ?? 0
    const previousHeight = previousHeightRef.current

    const MIN_DURATION = 0.15
    const MAX_DURATION = 0.27

    if (!previousHeightRef.current) {
      previousHeightRef.current = currentHeight
      return MIN_DURATION
    }

    const heightDifference = Math.abs(currentHeight - previousHeight!)
    previousHeightRef.current = currentHeight

    const duration = Math.min(
      Math.max(heightDifference / 500, MIN_DURATION),
      MAX_DURATION,
    )

    return duration
  }, [bounds.height])
  return (
    <Drawer.Root onOpenChange={onOpenChange} open={open}>
      <Drawer.Trigger>{trigger}</Drawer.Trigger>
      <Drawer.Portal>
        <Drawer.Overlay className="fixed inset-0 z-50 bg-black/15 backdrop-blur-[3px] dark:bg-black/15" />
        <Drawer.Content className="fixed inset-x-4 bottom-4 z-[9999] mx-auto max-h-[60vh] max-w-[361px] overflow-hidden rounded-[36px] bg-background outline-none md:mx-auto md:w-full">
          <motion.div
            animate={{
              height: bounds.height ?? 0,
              transition: {
                duration: 0.27,
                ease: [0.25, 1, 0.5, 1],
              },
            }}
          >
            <Drawer.Close asChild>
              <button
                type="button"
                data-vaul-no-drag=""
                className="absolute right-8 top-7 z-10 flex h-8 w-8 items-center justify-center rounded-full transition-transform focus:scale-95 active:scale-75"
              >
                <X className="h-4 w-4" />
              </button>
            </Drawer.Close>
            <div className="px-6 pb-6 pt-2.5 antialiased" ref={elementRef}>
              <AnimatePresence initial={false} mode="popLayout" custom={view}>
                <motion.div
                  initial={{ opacity: 0, scale: 0.96 }}
                  animate={{ opacity: 1, scale: 1, y: 0 }}
                  exit={{ opacity: 0, scale: 0.96 }}
                  key={view}
                  transition={{
                    duration: opacityDuration,
                    ease: [0.26, 0.08, 0.25, 1],
                  }}
                >
                  <SmallDrawerContent title={title} subtitle={subtitle}>
                    {children}
                  </SmallDrawerContent>
                </motion.div>
              </AnimatePresence>
            </div>
          </motion.div>
        </Drawer.Content>
      </Drawer.Portal>
    </Drawer.Root>
  )
}
