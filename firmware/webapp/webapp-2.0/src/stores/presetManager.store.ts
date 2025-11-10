import { BeamFile, parseFileFromJson } from "@/helpers/fileHelper"
import { Preset } from "@/models/preset.model"
import { Bank } from "@/models/presetManager.model"
import {
  getSelectedBankNumber,
  getSelectedPresetNumber,
  setSelectedBankNumber,
  useSelectedBankNumber,
} from "@/stores/appState.store"
import { create } from "zustand"
import { immer } from "zustand/middleware/immer"
import { convertPresetToFlatBuffer } from "@/helpers/flatbuffer.helpers"
import {
  DEFAULT_PRESET,
  DEFAULT_SEGMENT,
  numberToBankLetter,
} from "../../constants"
import { Segment } from "@/models/segment.model"

// Define the bankName type
type bankName = string

interface PresetManagerState {
  banks: Bank[]
  copiedPreset: Preset | null
}

export const usePresetManagerStore = create(
  immer<PresetManagerState>(() => ({
    copiedPreset: null,
    banks: [
      {
        name: "Default",
        presets: [
          {
            ...DEFAULT_PRESET,
            segments: [{ ...DEFAULT_SEGMENT }],
          },
          {
            ...DEFAULT_PRESET,
            segments: [{ ...DEFAULT_SEGMENT }],
          },
          {
            ...DEFAULT_PRESET,
            segments: [{ ...DEFAULT_SEGMENT }],
          },
          {
            ...DEFAULT_PRESET,
            segments: [{ ...DEFAULT_SEGMENT }],
          },
          {
            ...DEFAULT_PRESET,
            segments: [{ ...DEFAULT_SEGMENT }],
          },
          {
            ...DEFAULT_PRESET,
            segments: [{ ...DEFAULT_SEGMENT }],
          },
          {
            ...DEFAULT_PRESET,
            segments: [{ ...DEFAULT_SEGMENT }],
          },
        ],
      },
    ],
  })),
)

export function updateBank(bank: Bank) {
  usePresetManagerStore.setState((state) => {
    const selectedBankNumber = getSelectedBankNumber()
    state.banks[selectedBankNumber] = bank
  })
}

export const updateSegment = (
  bankIndex: number,
  presetIndex: number,
  segmentIndex: number,
  updatedSegment: Partial<Segment>,
) => {
  usePresetManagerStore.setState((draft) => {
    draft.banks[bankIndex].presets[presetIndex].segments[segmentIndex] = {
      ...draft.banks[bankIndex].presets[presetIndex].segments[segmentIndex],
      ...updatedSegment,
    }
  })
}

export function updatePreset(
  bankIndex: number,
  presetIndex: number,
  updatedPreset: Partial<Preset>,
) {
  usePresetManagerStore.setState((draft) => {
    draft.banks[bankIndex].presets[presetIndex] = {
      ...draft.banks[bankIndex].presets[presetIndex],
      ...updatedPreset,
    }
  })
}

export function useSelectedBankIsFull() {
  const selectedBank = useSelectedBank()
  return selectedBank?.presets.length >= 16
}

export function useSelectedBank() {
  const selectedBankNumber = useSelectedBankNumber()
  return usePresetManagerStore((state) => state.banks[selectedBankNumber])
}

export function setSelectedBank(selectedBank: bankName) {
  usePresetManagerStore.setState(() => ({ selectedBank }))
}

export function addPreset(preset: Bank["presets"][0]) {
  usePresetManagerStore.setState((state) => {
    const selectedBankNumber = getSelectedBankNumber()
    const bank = state.banks[selectedBankNumber]
    if (bank.presets.length >= 16) {
      throw new Error("Cannot add more than 16 presets to a bank")
    }
    bank.presets.push(preset)
  })
}

export function deletePreset(index: number) {
  usePresetManagerStore.setState((state) => {
    const selectedBankNumber = getSelectedBankNumber()
    state.banks[selectedBankNumber].presets.splice(index, 1)
  })
}

export function copyPreset(index: number) {
  usePresetManagerStore.setState((state) => {
    const bank = getSelectedBank()!

    const copy = { ...bank.presets[index] }
    copy.name = `${copy.name} - Copy`
    state.copiedPreset = copy
  })
}

export function usePresetInCache() {
  const cp = usePresetManagerStore((state) => state.copiedPreset)
  return cp !== null
}

export function pastePreset(index: number) {
  usePresetManagerStore.setState((state) => {
    const selectedBankNumber = getSelectedBankNumber()
    const bank = state.banks[selectedBankNumber]
    if (state.copiedPreset && bank.presets.length < 16) {
      //overwrite the preset at index
      state.copiedPreset.unsaved = true
      bank.presets[index] = state.copiedPreset

      convertPresetToFlatBuffer(state.copiedPreset)
    }
  })
}

export function duplicatePreset(index: number) {
  usePresetManagerStore.setState((state) => {
    const selectedBankNumber = getSelectedBankNumber()
    const bank = state.banks[selectedBankNumber]
    if (bank.presets.length >= 16) {
      throw new Error("Cannot add more than 16 presets to a bank")
    }
    const copy = { ...bank.presets[index] }
    copy.name = `${copy.name} - Duplicate`
    bank.presets.splice(index + 1, 0, copy)
  })
}

export function movePreset(from: number, to: number) {
  usePresetManagerStore.setState((state) => {
    const selectedBankNumber = getSelectedBankNumber()
    const bank = state.banks[selectedBankNumber]
    const [removed] = bank.presets.splice(from, 1)
    bank.presets.splice(to, 0, removed)
  })
}

export function selectNextBank() {
  usePresetManagerStore.setState((state) => {
    const index = state.banks.findIndex(
      (bank) => bank.name === getSelectedBank()!.name,
    )
    const nextIndex = (index + 1) % state.banks.length
    setSelectedBankNumber(nextIndex)
  })
}

export function selectPrevBank() {
  usePresetManagerStore.setState((state) => {
    const index = state.banks.findIndex(
      (bank) => bank.name === getSelectedBank()!.name,
    )
    const prevIndex = (index - 1 + state.banks.length) % state.banks.length
    setSelectedBankNumber(prevIndex)
  })
}

export function renameBank(name: bankName) {
  usePresetManagerStore.setState((state) => {
    const selectedBankNumber = getSelectedBankNumber()
    state.banks[selectedBankNumber].name = name
  })
}

export function renamePreset(name: string, index: number) {
  usePresetManagerStore.setState((state) => {
    const selectedBankNumber = getSelectedBankNumber()
    state.banks[selectedBankNumber].presets[index].name = name
    state.banks[selectedBankNumber].presets[index].unsaved = true
  })
}

export function exportAllBanksAsJson() {
  usePresetManagerStore.setState((state) => {
    const data: BeamFile = {
      type: "multipleBanks",
      banks: state.banks,
    }
    const json = JSON.stringify(data)
    //download the json
    const a = document.createElement("a")
    a.href = "data:text/json;charset=utf-8," + encodeURIComponent(json)
    a.download = "banks.beam"
    a.click()
  })
}

export function exportCurrentBankAsJson() {
  usePresetManagerStore.setState((state) => {
    const selectedBankNumber = getSelectedBankNumber()
    const data: BeamFile = {
      type: "bank",
      bank: state.banks[selectedBankNumber],
    }
    const json = JSON.stringify(data)
    //download the json
    const a = document.createElement("a")
    a.href = "data:text/json;charset=utf-8," + encodeURIComponent(json)
    a.download = "bank.beam"
    a.click()
  })
}

export function exportBankByIndex(index: number) {
  usePresetManagerStore.setState((state) => {
    const bank = state.banks[index]
    if (!bank) {
      throw new Error("Bank not found")
    }
    const data: BeamFile = {
      type: "bank",
      bank: bank,
    }
    const json = JSON.stringify(data)
    //download the json
    const a = document.createElement("a")
    a.href = "data:text/json;charset=utf-8," + encodeURIComponent(json)
    a.download = `bank-${bank.name}.beam`
    a.click()
  })
}

export function importBanksFromJson(json: string) {
  usePresetManagerStore.setState((state) => {
    try {
      const file = parseFileFromJson(json)
      if (file?.type === "multipleBanks") {
        state.banks = file.banks
      } else if (file?.type === "bank") {
        //check if a bank with the same name already exists
        const existingBank = state.banks.find(
          (bank) => bank.name === file.bank.name,
        )
        //delete the existing bank
        if (existingBank) {
          state.banks = state.banks.filter(
            (bank) => bank.name !== file.bank.name,
          )
        }
        //add the new bank
        state.banks = [...state.banks, file.bank]
      } else if (file?.type === "preset") {
        state.banks = [{ name: "Default", presets: [file.preset] }]
      }
    } catch {
      //do nothing
    }
  })
}

export function addBank(bank: Bank) {
  usePresetManagerStore.setState((state) => {
    state.banks.push(bank)
  })
}

export function setBanks(banks: Bank[]) {
  usePresetManagerStore.setState((state) => {
    state.banks = banks
  })
}

export function getSelectedBank() {
  return usePresetManagerStore.getState().banks[getSelectedBankNumber()]
}

export function setCurrentPreset(preset: Preset) {
  const selectedBankNumber = getSelectedBankNumber()
  const selectedPresetNumber = getSelectedPresetNumber()
  usePresetManagerStore.setState((state) => {
    state.banks[selectedBankNumber].presets[selectedPresetNumber] = preset
  })
}

export function exportPresetByIndex(bankIndex: number, presetIndex: number) {
  usePresetManagerStore.setState((state) => {
    const bank = state.banks[bankIndex]
    if (!bank) {
      throw new Error("Bank not found")
    }
    const preset = bank.presets[presetIndex]
    if (!preset) {
      throw new Error("Preset not found")
    }
    const data: BeamFile = {
      type: "preset",
      preset: preset,
    }
    const json = JSON.stringify(data)
    //download the json
    const a = document.createElement("a")
    a.href = "data:text/json;charset=utf-8," + encodeURIComponent(json)
    a.download = `preset-${numberToBankLetter[bankIndex]}-${preset.name}.beam`
    a.click()
  })
}
