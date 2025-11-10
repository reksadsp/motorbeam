import * as z from "zod"
import { SegmentSchema } from "./segment.model"
import { ScalingOperationSchema } from "./scalingOperations.mode"
import { ExtendedScaleNameSchema } from "../helpers/scale.helpers"
// Create Zod schemas for your custom types
export enum AnimationType {
  OFF = 0,
  HIGHLIGHT = 1,
  FLASH = 2,
  SPARKLE = 3,
  BEAM = 4,
}

// Zod schema for CurveType enum
export const AnimationTypeSchema = z.nativeEnum(AnimationType)
// Create schema for the Preset interface
export const presetSchema = z.object({
  name: z.string().catch("unnamed Preset"),
  segments: z.array(SegmentSchema).catch([]),
  spacing: z.number().catch(1),
  rootNote: z.number().catch(0),
  scaleName: ExtendedScaleNameSchema.catch("none"),
  scalingOperations: z.array(ScalingOperationSchema).catch([]),
  chokeActive: z.boolean().catch(false),
  chokeCC: z.number().catch(20),
  sendChokeNote: z.boolean().catch(false),
  sendChokePB: z.boolean().catch(false),
  sendChokeCC: z.boolean().catch(false),
  chokeCh: z.number().catch(5),
  chokeNote: z.number().catch(36),
  chokeColor: z.string().catch("#FF0000"),
  sendTrig: z.boolean().catch(false),
  trigNote: z.number().catch(48),
  trigCh: z.number().catch(10),
  unsaved: z.boolean().catch(false),
  animationType: AnimationTypeSchema.catch(AnimationType.HIGHLIGHT),
  transpose: z.number().catch(0), // Added transpose field
})

export type Preset = z.infer<typeof presetSchema>
