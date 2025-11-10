import { Preset } from "./preset.model"
import { z } from "zod"
import { presetSchema } from "./preset.model"

export enum BANK_NAME {
  "A" = 0,
  "B" = 1,
  "C" = 2,
  "D" = 3,
  "E" = 4,
  "F" = 5,
  "G" = 6,
  "H" = 7,
}

export interface Bank {
  name: string
  presets: Preset[]
}
export interface PresetManager {
  banks: Bank[]
}

export const BankSchema = z.object({
  name: z.string(),
  presets: z.array(presetSchema),
})

export const PresetManagerSchema = z.object({
  banks: z.array(BankSchema),
})

// You can also create types from the schemas if needed
export type BankFromSchema = z.infer<typeof BankSchema>
export type PresetManagerFromSchema = z.infer<typeof PresetManagerSchema>
