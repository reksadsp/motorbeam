import * as z from "zod"
// Create Zod schemas for your custom types
export enum progChangeCh {
  CH1 = 0,
  CH2 = 1,
  CH3 = 2,
  CH4 = 3,
  CH5 = 4,
  CH6 = 5,
  CH7 = 6,
  CH8 = 7,
  CH9 = 8,
  CH10 = 9,
  CH11 = 10,
  CH12 = 11,
  CH13 = 12,
  CH14 = 13,
  CH15 = 14,
  CH16 = 15,
  ALL = 16,
}
export const progChangeSchema = z.nativeEnum(progChangeCh)
// Create schema for the Settings interface
export const settingsSchema = z.object({
  sensitivity: z.number().catch(25),
  brightnessFront: z.number().catch(50),
  brightnessBack: z.number().catch(50),
  sendNote: z.boolean().catch(true),
  receiveProgChange: z.boolean().catch(false),
  wifiName: z.string().catch("Drumbeam"),
  wifiPassword: z.string().catch("supersafe"),
  midiName: z.string().catch("drumbeam"),
  triggerThreshold: z.number().catch(1200),
  usbToTrs: z.boolean().catch(false),
  trsToUsb: z.boolean().catch(true),
  trsToTrs: z.boolean().catch(true),
  progChangeCh: progChangeSchema.catch(16),
  chokeThreshold: z.number().catch(50),
})

export type GlobalSettingsModel = z.infer<typeof settingsSchema>
