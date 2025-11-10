import { setPreset } from "@/stores/preset.store"
import { getSelectedBank } from "@/stores/presetManager.store"
import { useWebSocketStore } from "@/stores/websocket.store"
import { create } from "zustand"

export type colorScheme = "light" | "dark" | "system"

interface appState {
  isInitializing: boolean
  selectedBank: number
  selectedPreset: number
  selectedSegment: number
  hitResponse: number | null
  colorScheme: colorScheme
  isMenuOpen: boolean
}

export const useAppStateStore = create<appState>(() => ({
  isInitializing: true,
  selectedBank: 0,
  selectedPreset: 0,
  selectedSegment: -1,
  hitResponse: null,
  isMenuOpen: false,
  colorScheme: "system",
}))

export type initializingStates =
  | "CONNECTING"
  | "LOADING_BANKS"
  | "DONE"
  | "DISCONNECTED"

export const useConnectingAndInitializing: () => initializingStates = () => {
  const connectionState = useWebSocketStore((state) => state.status)
  const isInitializing = useAppStateStore((state) => state.isInitializing)
  if (connectionState === "CONNECTING") {
    return "CONNECTING"
  }
  if (connectionState === "DISCONNECTED") {
    return "DISCONNECTED"
  }
  if (isInitializing) {
    return "LOADING_BANKS"
  }
  return "DONE"
}

export const useColorScheme = () => {
  return useAppStateStore((state) => state.colorScheme)
}

export const setColorScheme = (colorScheme: colorScheme) => {
  useAppStateStore.setState(() => ({ colorScheme }))
}

export const useHitResponse = () => {
  return useAppStateStore((state) => state.hitResponse)
}

export const setHitResponse = (hitResponse: number | null) => {
  if (hitResponse === null) {
    return
  }
  useAppStateStore.setState(() => ({
    selectedSegment: hitResponse,
  }))
}

export const getHitResponse = () => {
  return useAppStateStore.getState().hitResponse
}

export const setIsInitializing = (isInitializing: boolean) => {
  useAppStateStore.setState(() => ({ isInitializing }))
}

export const setSelectedBankNumber = (selectedBank: number) => {
  useAppStateStore.setState(() => ({ selectedBank }))
}

export const getSelectedBankNumber = () => {
  return useAppStateStore.getState().selectedBank
}

export const useSelectedBankNumber = () => {
  return useAppStateStore((state) => state.selectedBank)
}

export const setSelectedPreset = (selectedPreset: number) => {
  useAppStateStore.setState(() => ({ selectedPreset }))
}

export const getSelectedSegment = () => {
  return useAppStateStore.getState().selectedSegment
}

export const useSelectedSegment = () => {
  return useAppStateStore((state) => state.selectedSegment)
}

export const setSelectedSegment = (selectedSegment: number) => {
  useAppStateStore.setState(() => ({ selectedSegment }))
}

export const getSelectedPresetNumber = () => {
  return useAppStateStore.getState().selectedPreset
}

export const setSelectedPresetNumber = (selectedPreset: number) => {
  useAppStateStore.setState(() => ({ selectedPreset }))
}

export const nextPreset = () => {
  const selectedPreset = getSelectedPresetNumber()
  const nextPreset = (selectedPreset + 1) % 16
  setSelectedPresetNumber(nextPreset)
  const bank = getSelectedBank()
  if (bank) {
    setPreset(bank.presets[nextPreset])
  }
}

export const prevPreset = () => {
  const selectedPreset = getSelectedPresetNumber()
  const prevPreset = (selectedPreset - 1) % 16
  setSelectedPresetNumber(prevPreset)
  const bank = getSelectedBank()
  if (bank) {
    setPreset(bank.presets[prevPreset])
  }
}

export const useSelectedSegmentNumber = () => {
  return useAppStateStore((state) => state.selectedSegment)
}

export const useSelectedPresetNumber = () => {
  return useAppStateStore((state) => state.selectedPreset)
}

export const toggleMenu = () => {
  useAppStateStore.setState((state) => ({ isMenuOpen: !state.isMenuOpen }))
}

export const useIsMenuOpen = () => {
  return useAppStateStore((state) => state.isMenuOpen)
}
