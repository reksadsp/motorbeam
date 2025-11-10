import { WEBSOCKET_URL } from "../../constants"
import { useWebSocketStore } from "@/stores/websocket.store"
import { Plus, RotateCcw, X } from "lucide-react"
import { Drawer } from "vaul"
import { cn } from "@/lib/utils"
import { AnimatePresence, motion } from "framer-motion"
import { useMemo, useRef } from "react"
import { useMeasure } from "@uidotdev/usehooks"

export function Button({
  children,
  onClick,
  className,
}: {
  children: React.ReactNode
  onClick: () => void
  className?: string
}) {
  return (
    <button
      type="button"
      data-vaul-no-drag=""
      className={cn(
        "focus-visible:shadow-focus-ring-button flex h-12 w-full items-center gap-[15px] rounded-[16px] bg-[#F7F8F9] px-4 text-[17px] font-semibold text-[#222222] transition-transform focus:scale-95 active:scale-95 md:font-medium",
        className,
      )}
      onClick={onClick}
    >
      {children}
    </button>
  )
}

const ConnectionStatusLabels = {
  CONNECTED: "Connected to Drumbeam",
  DISCONNECTED: "Disconnected from Drumbeam",
  CONNECTING: "Connecting to Drumbeam",
  DISCONNECTING: "Disconnecting from Drumbeam",
  ERROR: "Connection Error",
}

function ReconnectButton({ onClick }: { onClick: () => void }) {
  return (
    <Button onClick={onClick}>
      <RotateCcw className="h-4 w-4" />
      Reconnect
    </Button>
  )
}

function ConnectButton({ onClick }: { onClick: () => void }) {
  return (
    <Button onClick={onClick}>
      <Plus className="h-4 w-4" />
      Connect
    </Button>
  )
}

function ConnectionStatusLabel({
  status,
}: {
  status: keyof typeof ConnectionStatusLabels
}) {
  return (
    <div className="text-sm text-muted-foreground">
      {ConnectionStatusLabels[status]}
    </div>
  )
}

function DisconnectButton({ onClick }: { onClick: () => void }) {
  return (
    <Button
      onClick={onClick}
      className="bg-orange-100 text-orange-400 dark:bg-orange-200 dark:text-orange-600"
    >
      <X className="h-5 w-5" strokeWidth={2} />
      Disconnect
    </Button>
  )
}

function ConnectionDrawerContent() {
  const connectionState = useWebSocketStore((state) => state.status)
  const connect = useWebSocketStore((state) => state.connect)
  const disconnect = useWebSocketStore((state) => state.disconnect)

  const reconnect = () => {
    disconnect()
    connect(WEBSOCKET_URL)
  }

  return (
    <div className="flex flex-col gap-4">
      <header className="mb-4 flex h-[72px] flex-col justify-center border-b pl-2">
        <h2 className="text-[19px] font-semibold md:font-medium">Connection</h2>
        <ConnectionStatusLabel status={connectionState} />
      </header>
      <div className="flex flex-col gap-4">
        {connectionState === "DISCONNECTED" ? (
          <ConnectButton onClick={reconnect} />
        ) : null}
        {connectionState === "CONNECTING" || connectionState === "CONNECTED" ? (
          <ReconnectButton onClick={reconnect} />
        ) : null}
        {connectionState === "CONNECTED" ? (
          <DisconnectButton onClick={disconnect} />
        ) : null}
      </div>
    </div>
  )
}

export function ConnectionDrawer({ trigger }: { trigger: React.ReactNode }) {
  const view = useWebSocketStore((state) => state.status)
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
    <Drawer.Root>
      <Drawer.Trigger>{trigger}</Drawer.Trigger>
      <Drawer.Portal>
        <Drawer.Overlay className="fixed inset-0 z-20 bg-black/10 dark:bg-white/10" />
        <Drawer.Content className="fixed inset-x-4 bottom-4 z-20 mx-auto max-w-[361px] overflow-hidden rounded-[36px] bg-background outline-none md:mx-auto md:w-full">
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
                  <ConnectionDrawerContent />
                </motion.div>
              </AnimatePresence>
            </div>
          </motion.div>
        </Drawer.Content>
      </Drawer.Portal>
    </Drawer.Root>
  )
}
