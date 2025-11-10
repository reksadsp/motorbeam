import { presetSchema } from "@/models/preset.model"
import { BankSchema } from "@/models/presetManager.model"
import { z } from "zod"

export const bankFileSchema = z.object({
  type: z.literal("bank"),
  bank: BankSchema,
})

export const presetFileSchema = z.object({
  type: z.literal("preset"),
  preset: presetSchema,
})

export const multipleBanksFileSchema = z.object({
  type: z.literal("multipleBanks"),
  banks: z.array(BankSchema),
})

export const fileSchema = z.union([
  bankFileSchema,
  presetFileSchema,
  multipleBanksFileSchema,
])
export type BankFile = z.infer<typeof bankFileSchema>
export type PresetFile = z.infer<typeof presetFileSchema>
export type MultipleBanksFile = z.infer<typeof multipleBanksFileSchema>
export type BeamFile = z.infer<typeof fileSchema>

export function parseFile(file: File) {
  return fileSchema.parse(file)
}

export function parseFileFromJson(json: string) {
  try {
    return fileSchema.parse(JSON.parse(json))
  } catch {
    return null
  }
}
