import { z } from "zod"
import { ScalingOperationSchema } from "./scalingOperations.mode"

export enum CurveType {
  LINEAR = 0,
  EXPONENTIAL = 1,
  LOGARITHMIC = 2,
}

// Zod schema for CurveType enum
export const CurveTypeSchema = z.nativeEnum(CurveType)

// Zod schema for Segment
export const SegmentSchema = z.object({
  note: z.number().catch(60),
  cc: z.number().catch(0),
  ch: z.number().catch(1),
  sendCC: z.boolean().catch(false),
  width: z.number().catch(1),
  noteLength: z.number().catch(1),
  colorFront: z.string().catch("#FF0000"),
  colorBack: z.string().catch("#FF0000"),
  colorLinked: z.boolean().catch(true),
  velocityMin: z.number().catch(0),
  velocityMax: z.number().catch(127),
  velocityCurve: CurveTypeSchema.catch(CurveType.LINEAR),
  ccMin: z.number().catch(0),
  ccMax: z.number().catch(127),
  ccCurve: CurveTypeSchema.catch(CurveType.LINEAR),
  startPosition: z.number().nullable().catch(0),
  scalingOperations: z.array(ScalingOperationSchema).catch([]),
})

// Type inference from the schema
export type Segment = z.infer<typeof SegmentSchema>
