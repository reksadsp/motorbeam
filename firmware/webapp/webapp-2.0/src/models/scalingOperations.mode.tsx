import { z } from "zod"

export const ScalingOperationSchema = z.enum([
  "increase",
  "decrease",
  "passivelyIncrease",
  "passivelyDecrease",
])
export type ScalingOperation = z.infer<typeof ScalingOperationSchema>
