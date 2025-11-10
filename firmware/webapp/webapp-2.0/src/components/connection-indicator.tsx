import { cn } from "@/lib/utils"
import { useWebSocketStore } from "@/stores/websocket.store"

const ConnectionStateColor = {
  CONNECTED: "bg-green-500",
  CONNECTING: "bg-yellow-500",
  DISCONNECTED: "bg-red-500",
  ERROR: "bg-red-500",
}

function ConnectionIndicator() {
  const connectionState = useWebSocketStore((state) => state.status)
  const color = ConnectionStateColor[connectionState]

  return (
    <div className="flex h-full items-center gap-1 p-3">
      <div
        className={cn(
          "h-3 w-3 rounded-full",
          color,
          connectionState === "CONNECTING" && "animate-pulse",
        )}
      />
    </div>
  )
}

export default ConnectionIndicator
