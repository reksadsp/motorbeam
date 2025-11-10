import { ThemeProvider } from "@/components/theme-provider"
import TopBar from "@/components/top-bar"
import {
  convertSettingsToFlatBuffer,
  convertToBank,
  convertToGlobalSettings,
  convertToHitResponse,
  convertToPresetAndBankSelect,
  getMessageType,
} from "@/helpers/flatbuffer.helpers"
import { Bank } from "@/models/presetManager.model"
import {
  initializingStates,
  setHitResponse,
  setIsInitializing,
  setSelectedBankNumber,
  setSelectedPresetNumber,
  useAppStateStore,
  useConnectingAndInitializing,
} from "@/stores/appState.store"
import { setPreset } from "@/stores/preset.store"
import { setBanks, usePresetManagerStore } from "@/stores/presetManager.store"
import { init as initPresetManagerSubscriber } from "@/stores/presetManager.subscriber"
import { setSettings, useSettingsStore } from "@/stores/settings.store"
import {
  sendWebSocketBuffer,
  useWebSocketStore,
} from "@/stores/websocket.store"
import { AnyMessage } from "@/types/flatbuffers/all"
import { Outlet, createRootRoute } from "@tanstack/react-router"
import { useEffect } from "react"
import { WEBSOCKET_URL } from "../../constants"
import { cn } from "@/lib/utils"

initPresetManagerSubscriber()

export const Route = createRootRoute({
  component: RootComponent,
})

function RootComponent() {
  const { isInitializing, colorScheme } = useAppStateStore()
  const navigate = Route.useNavigate()
  const initializingState = useConnectingAndInitializing()

  useDrumbeamWebSocket()
  useWebSocketConnectionHandler()
  useMessageHandler()
  useSettingsChangeHandler()

  useEffect(() => {
    if (!isInitializing) {
      navigate({ to: "/preset" })
    }
  }, [isInitializing, navigate])

  return (
    <div data-vaul-drawer-wrapper>
      <ThemeProvider
        attribute="class"
        themes={["light", "dark", "system"]}
        enableSystem={colorScheme === "system"}
        disableTransitionOnChange
      >
        <div className="h-dvh max-h-dvh bg-background p-2">
          <TopBar />
          <div className="mx-auto w-full max-w-screen-md px-2 pt-2">
            {initializingState !== "DONE" ? (
              <InitializingStatus initializingState={initializingState} />
            ) : (
              <Outlet />
            )}
          </div>
        </div>
      </ThemeProvider>
    </div>
  )
}

// Components

function useDrumbeamWebSocket(): void {
  useEffect(() => {
    useWebSocketStore.getState().connect(WEBSOCKET_URL)
    return () => {
      useWebSocketStore.getState().disconnect()
    }
  }, [])
}

function useWebSocketConnectionHandler(): void {
  const status = useWebSocketStore((state) => state.status)

  useEffect(() => {
    if (status === "CONNECTED") {
      setIsInitializing(true)
      const { sendText } = useWebSocketStore.getState()
      sendText("getAllPresets")
      sendText("getSelectedPresetAndBank")
      sendText("getSettings")
    }
  }, [status])
}

function useSettingsChangeHandler(): void {
  const settings = useSettingsStore((state) => state.settings)
  const isInitializing = useAppStateStore((state) => state.isInitializing)

  useEffect(() => {
    // Only run when not initializing
    if (!isInitializing && settings) {
      console.log("Settings before serialization:", settings)
      sendWebSocketBuffer(convertSettingsToFlatBuffer(settings))

      // setSettings(settings)
    }
  }, [settings, isInitializing])
}

function useMessageHandler(): void {
  const lastMessage = useWebSocketStore((state) => state.lastMessage)

  useEffect(() => {
    if (!lastMessage) return

    if (typeof lastMessage.data === "string") {
      return // Handle string messages if needed
    }

    handleBinaryMessage(lastMessage.data as Blob, setBanks)
  }, [lastMessage])
}

async function handleBinaryMessage(
  data: Blob,
  setBanks: (banks: Bank[]) => void,
) {
  const arrayBuffer = await data.arrayBuffer()
  const uint8Array = new Uint8Array(arrayBuffer)
  const messageType = getMessageType(uint8Array)

  switch (messageType) {
    case AnyMessage.BankResponse: {
      const bankResponse = convertToBank(uint8Array)
      if (bankResponse) setBanks(bankResponse)
      break
    }

    case AnyMessage.PresetAndBankSelect: {
      const presetAndBankSelect = convertToPresetAndBankSelect(uint8Array)
      if (presetAndBankSelect) {
        const { bankIndex, presetIndex } = presetAndBankSelect
        const banks = usePresetManagerStore.getState().banks
        const bank = banks[bankIndex]

        setSelectedBankNumber(bankIndex)
        setSelectedPresetNumber(presetIndex)
        setPreset(bank.presets[presetIndex])
      }

      if (useAppStateStore.getState().isInitializing) {
        setIsInitializing(false)
      }
      break
    }

    case AnyMessage.HitResponse: {
      const hitResponse = convertToHitResponse(uint8Array)
      if (hitResponse) setHitResponse(hitResponse.segmentIndex)

      break
    }
    case AnyMessage.GlobalSettings: {
      const Globalsettings = convertToGlobalSettings(uint8Array)
      if (Globalsettings) setSettings(Globalsettings)
      break
    }

    default:
      console.info("unknown message type", messageType)
  }
}

function InitializingStatus({
  initializingState,
}: {
  initializingState: initializingStates
}) {
  if (initializingState === "DONE") return null

  const statusMessages: Record<Exclude<initializingStates, "DONE">, string> = {
    CONNECTING: "Connecting...",
    LOADING_BANKS: "Loading banks...",
    DISCONNECTED: "Disconnected",
  }

  const isPulsing =
    initializingState === "CONNECTING" || initializingState === "LOADING_BANKS"

  return (
    <div className="flex flex-col items-center justify-center gap-4">
      <p
        className={cn(
          "text-sm italic text-muted-foreground",
          isPulsing && "animate-pulse",
        )}
      >
        {statusMessages[initializingState]}
      </p>
    </div>
  )
}
