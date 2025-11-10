import { GlobalSettingsModel, progChangeCh } from "@/models/settings.model"

import { create } from "zustand"
import { DEFAULT_SETTINGS } from "../../constants"
// import {
//   SENSITIVITY_MAX,
//   SENSITIVITY_MIN,
//   BRIGHTNESS_LOW,
//   BRIGHTNESS_HIGH,
// } from "../../constants"
// import { Settings } from "lucide-react"

export interface SettingsState {
  settings: GlobalSettingsModel
}
//zum test mit defaults initialisiert
export const useSettingsStore = create<SettingsState>(() => ({
  settings: DEFAULT_SETTINGS,
}))

export function setSettings(settings: GlobalSettingsModel) {
  useSettingsStore.setState(() => ({ settings }))
}

export function useCurrentSettings() {
  return useSettingsStore((state) => state.settings)
}

export function setSensitivity(sensitivity: number) {
  useSettingsStore.setState((state) => ({
    settings: { ...state.settings!, sensitivity },
  }))
}

export function setBrightnessFront(brightnessFront: number) {
  useSettingsStore.setState((state) => ({
    settings: { ...state.settings!, brightnessFront },
  }))
}

export function setBrightnessBack(brightnessBack: number) {
  useSettingsStore.setState((state) => ({
    settings: { ...state.settings!, brightnessBack },
  }))
}

export function setSendNote(sendNote: boolean) {
  useSettingsStore.setState((state) => ({
    settings: { ...state.settings!, sendNote },
  }))
}

export function setSendCC(sendCC: boolean) {
  useSettingsStore.setState((state) => ({
    settings: { ...state.settings!, sendCC },
  }))
}

export function setReceiveProgChange(receiveProgChange: boolean) {
  useSettingsStore.setState((state) => ({
    settings: { ...state.settings!, receiveProgChange },
  }))
}

export function setMidiName(midiName: string) {
  useSettingsStore.setState((state) => ({
    settings: { ...state.settings!, midiName },
  }))
}

export function getMidiName() {
  return useSettingsStore.getState().settings.midiName
}

export function setWifiName(wifiName: string) {
  useSettingsStore.setState((state) => ({
    settings: { ...state.settings!, wifiName },
  }))
}

export function setWifiPass(wifiPassword: string) {
  useSettingsStore.setState((state) => ({
    settings: { ...state.settings!, wifiPassword },
  }))
}

export function setTriggerThreshold(triggerThreshold: number) {
  useSettingsStore.setState((state) => ({
    settings: { ...state.settings!, triggerThreshold },
  }))
}

export function setUsbToTrs(usbToTrs: boolean) {
  useSettingsStore.setState((state) => ({
    settings: { ...state.settings!, usbToTrs },
  }))
}

export function setTrsToUsb(trsToUsb: boolean) {
  useSettingsStore.setState((state) => ({
    settings: { ...state.settings!, trsToUsb },
  }))
}

export function setTrsToTrs(trsToTrs: boolean) {
  useSettingsStore.setState((state) => ({
    settings: { ...state.settings!, trsToTrs },
  }))
}

export function setProgChangeCh(progChangeCh: progChangeCh) {
  useSettingsStore.setState((state) => ({
    settings: { ...state.settings!, progChangeCh },
  }))
}

export function setChokeThreshold(chokeThreshold: number) {
  useSettingsStore.setState((state) => ({
    settings: { ...state.settings!, chokeThreshold },
  }))
}
