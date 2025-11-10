import { NUM_LEDS } from "../../constants"
const floor = Math.floor

export const calculateSegmentWidth = (
  numSegments: number,
  spacing: number,
  numLeds: number = NUM_LEDS,
): number => {
  return floor((numLeds - (numSegments - 1) * spacing) / numSegments)
}

export const calculatePadding = (
  numSegments: number,
  spacing: number,
  numLeds: number = NUM_LEDS,
): number => {
  const w = calculateSegmentWidth(numSegments, spacing, numLeds)
  return numLeds - (numSegments - 1) * spacing - numSegments * w
}
