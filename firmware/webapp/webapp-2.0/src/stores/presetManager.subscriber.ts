import { presetToUpdateFlatBufferMessage } from "@/helpers/flatbuffer.helpers"
import { Preset } from "@/models/preset.model"
import { Bank } from "@/models/presetManager.model"
import { useAppStateStore } from "@/stores/appState.store"
import { sendWebSocketBuffer } from "@/stores/websocket.store"
import { shallow } from "zustand/shallow"
import { usePresetManagerStore } from "./presetManager.store"

const flatten = (banks: Bank[]) =>
  banks.reduce<Record<string, Preset>>(
    (map: Record<string, Preset>, b: Bank, bankIndex: number) => {
      b.presets.forEach((p: Preset, presetIndex: number) => {
        map[`${bankIndex}:${presetIndex}`] = p // Use indices for the key
      })
      return map
    },
    {},
  )

// 2) Initialize previous-map
let prevBanks = usePresetManagerStore.getState().banks
let prevMap = flatten(prevBanks)

// 3) Subscribe to the store, select banks, shallow compare, then diff
export const init = () => {
  usePresetManagerStore.subscribe((state) => {
    // Removed unused _prevState
    const newBanks = state.banks
    // Use the shallow equality function manually
    if (shallow(newBanks, prevBanks)) {
      return // No change in banks array based on shallow comparison
    }

    const nextMap = flatten(newBanks)

    for (const key in nextMap) {
      // object-identity check tells us "that one" changed
      if (nextMap[key] !== prevMap[key]) {
        const [bankIndexStr, presetIndexStr] = key.split(":") // Key is now "bankIndex:presetIndex"
        const bankIndex = parseInt(bankIndexStr, 10)
        const presetIndex = parseInt(presetIndexStr, 10)
        const changed = nextMap[key]
        // Example usage: Log the indices and the changed preset

        if (!useAppStateStore.getState().isInitializing) {
          console.log("sending preset to websocket", changed)
          sendWebSocketBuffer(
            presetToUpdateFlatBufferMessage(changed, bankIndex, presetIndex),
          )
        }
      }
    }

    // Check for removed presets
    for (const key in prevMap) {
      if (!(key in nextMap)) {
        const [bankIndexStr, presetIndexStr] = key.split(":")
        const bankIndex = parseInt(bankIndexStr, 10)
        const presetIndex = parseInt(presetIndexStr, 10)
        console.log(
          `Preset at bank ${bankIndex}, preset ${presetIndex} removed`,
        )
      }
    }

    prevMap = nextMap
    prevBanks = newBanks // Update prevBanks for the next comparison
  })
}
