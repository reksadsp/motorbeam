import { create } from "zustand"
import { DEFAULT_PING_INTERVAL_TIME } from "../../constants"
import { DEFAULT_MAX_MISSED_PONGS } from "../../constants"

export type WebSocketStatus =
  | "CONNECTING"
  | "CONNECTED"
  | "DISCONNECTED"
  | "ERROR"

export interface WebSocketMessage {
  data: string
  id: number
}

interface WebSocketStore {
  socket: WebSocket | null
  status: WebSocketStatus
  lastMessage: WebSocketMessage | null
  url: string | null
  pingInterval: number | null
  missedPongs: number
  maxMissedPongs: number
  pingIntervalTime: number
  lastPongTime: number | null
  isReconnecting: boolean
  connect: (url: string) => void
  disconnect: () => void
  reconnect: () => void
  sendMessage: (message: string | object) => void
  sendBuffer: (buffer: Uint8Array) => void
  sendText: (text: string) => void
  startPingPong: () => void
  stopPingPong: () => void
  handlePong: () => void
}

const isConnected = (
  socket: WebSocket | null,
  status: WebSocketStatus,
): boolean => socket !== null && status === "CONNECTED"

export const useWebSocketStore = create<WebSocketStore>((set, get) => ({
  socket: null,
  status: "DISCONNECTED",
  lastMessage: null,
  url: null,
  pingInterval: null,
  missedPongs: 0,
  maxMissedPongs: DEFAULT_MAX_MISSED_PONGS,
  pingIntervalTime: DEFAULT_PING_INTERVAL_TIME,
  lastPongTime: null,
  isReconnecting: false,

  connect: (
    url: string,
    maxMissedPongs: number = DEFAULT_MAX_MISSED_PONGS,
    pingIntervalTime: number = DEFAULT_PING_INTERVAL_TIME,
  ) => {
    set({ maxMissedPongs, pingIntervalTime })
    const currentSocket = get().socket
    if (currentSocket) {
      if (get().isReconnecting) {
        currentSocket.onclose = null
        currentSocket.onerror = null
      }
      currentSocket.close()
    }

    try {
      const socket = new WebSocket(url)

      socket.onopen = () => {
        // console.log("WebSocket connected, waiting before starting ping-pong")
        set({ status: "CONNECTED", socket, url, missedPongs: 0 })
        setTimeout(() => {
          if (get().status === "CONNECTED") {
            // console.log("Starting ping-pong mechanism")
            get().startPingPong()
          }
        }, 1000)
      }

      socket.onmessage = (event) => {
        if (event.data === "pong") {
          get().handlePong()
          return
        }

        const message: WebSocketMessage = {
          data: event.data,
          id: Date.now(),
        }

        set({ lastMessage: message })
      }

      socket.onerror = () => {
        // console.log("WebSocket error:", error)
        set({ status: "ERROR" })
        get().stopPingPong()
      }

      socket.onclose = () => {
        // console.log(
        //   "WebSocket closed with code:",
        //   event.code,
        //   "reason:",
        //   event.reason,
        // )
        set({ status: "DISCONNECTED", socket: null })
        get().stopPingPong()
      }

      set({ socket, status: "CONNECTING" })
    } catch {
      // console.error("WebSocket connection error:", error)
      set({ status: "ERROR", socket: null })
    }
  },

  disconnect: () => {
    // console.log("disconnect called")
    const { socket, isReconnecting } = get()
    get().stopPingPong()
    if (socket) {
      if (isReconnecting) {
        socket.onclose = () =>
          // console.log("Ignoring close event during reconnection")
          (socket.onerror = null)
      }
      socket.close()
      set({ socket: null, status: "DISCONNECTED" })
    }
  },

  reconnect: () => {
    // console.log("reconnect")
    const { url } = get()
    if (url) {
      set({ isReconnecting: true })
      get().disconnect()
      get().connect(url)
      set({ isReconnecting: false })
    }
  },

  sendMessage: (message: string | object) => {
    const { socket, status } = get()

    if (isConnected(socket, status)) {
      const messageString =
        typeof message === "string" ? message : JSON.stringify(message)
      socket!.send(messageString)
    }
  },

  sendBuffer: (buffer: Uint8Array) => {
    const { socket, status } = get()

    if (isConnected(socket, status)) {
      socket!.send(buffer)
    }
  },

  sendText: (text: string) => {
    const { socket, status } = get()

    if (isConnected(socket, status)) {
      socket!.send(text)
    }
  },

  startPingPong: () => {
    get().stopPingPong()

    const pingInterval = window.setInterval(() => {
      const { missedPongs, maxMissedPongs, status } = get()

      if (status !== "CONNECTED") {
        // console.log("Not sending ping - connection status:", status)
        return
      }

      if (missedPongs >= maxMissedPongs) {
        console.warn(
          `Missed ${missedPongs} pongs (threshold: ${maxMissedPongs}), reconnecting...`,
        )
        get().stopPingPong()
        get().reconnect()
        return
      }

      // console.log(`Sending ping (missed pongs: ${missedPongs})`)
      get().sendText("ping")
      set((state) => ({ missedPongs: state.missedPongs + 1 }))
    }, get().pingIntervalTime)

    set({ pingInterval })
  },

  stopPingPong: () => {
    const { pingInterval } = get()
    if (pingInterval !== null) {
      clearInterval(pingInterval)
      set({ pingInterval: null })
    }
  },

  handlePong: () => {
    const previousMissedPongs = get().missedPongs
    if (previousMissedPongs > 0) {
      // console.log(
      //   `Received pong, resetting missed pongs counter from ${previousMissedPongs} to 0`,
      // )
    }
    set({ missedPongs: 0, lastPongTime: Date.now() })
  },
}))

export const sendWebSocketMessage = (message: string | object): void => {
  useWebSocketStore.getState().sendMessage(message)
}

export const sendWebSocketBuffer = (buffer: Uint8Array): void => {
  useWebSocketStore.getState().sendBuffer(buffer)
}

export const sendWebSocketText = (text: string): void => {
  useWebSocketStore.getState().sendText(text)
}
