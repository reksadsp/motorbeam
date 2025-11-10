import { cn } from "@/lib/utils"
import {
  toggleMenu,
  useConnectingAndInitializing,
} from "@/stores/appState.store"
import { Link } from "@tanstack/react-router"
import { EllipsisVertical } from "lucide-react"
import { ConnectionDrawer } from "./connection-drawer"
import ConnectionIndicator from "./connection-indicator"
import FullScreenMenu from "./full-screen-menu"
import { Button } from "./ui/button"
import { getMidiName } from "@/stores/settings.store"

function TopBar() {
  const initializingState = useConnectingAndInitializing()
  const isLoading =
    initializingState == "LOADING_BANKS" || initializingState == "CONNECTING"

  return (
    <>
      <FullScreenMenu />

      <div
        className="fixed left-0 right-0 top-0 z-40 flex w-full flex-row bg-background"
        onClick={toggleMenu}
      >
        <div
          key="topbar"
          className="top-2 z-40 m-2 mb-0 flex h-[48px] w-full items-center justify-between rounded-md bg-secondary px-1"
        >
          <div className="flex w-12 items-center">
            <Button
              size="icon"
              variant="ghost"
              className="grid place-items-center"
            >
              <EllipsisVertical className="-ml-3 h-6 w-6" />
            </Button>
          </div>
          <div className="absolute left-1/2 top-1/2 mt-1 -translate-x-1/2 -translate-y-1/2">
            <Link to="/preset" className="block" disabled>
              <span
                className={cn(
                  "text-3xl font-light uppercase tracking-wider text-foreground",
                  isLoading && "animate-pulse",
                  initializingState == "DISCONNECTED" && "text-red-500",
                )}
                style={{ fontSize: "medium", fontWeight: "bold" }}
              >
                <text className="text-gray-400">{getMidiName()}</text>
              </span>
            </Link>
          </div>
          <div
            className="flex w-12 items-center justify-end"
            onClick={(e) => e.stopPropagation()}
          >
            <ConnectionDrawer trigger={<ConnectionIndicator />} />
          </div>
        </div>
      </div>

      <div className="h-[48px]" />
    </>
  )
}

export default TopBar
