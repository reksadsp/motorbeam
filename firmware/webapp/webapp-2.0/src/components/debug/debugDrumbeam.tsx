import { calculatePadding } from "@/helpers/segment.helpers"
import { useSelectedSegment } from "@/stores/appState.store"
import { calculatePositions, useCurrentPreset } from "@/stores/preset.store"
import { useEffect } from "react"
import { NUM_LEDS } from "../../../constants"

type Led = {
  color: string
}
export function DabugLenghtInfos() {
  const preset = useCurrentPreset()
  const totalLength = preset?.segments.reduce(
    (acc, segment) => acc + segment.width,
    0,
  )
  const numSegments = preset?.segments.length
  const padding = calculatePadding(numSegments!, preset!.spacing)
  const totalLengthWithPadding = totalLength! + padding
  const spacingLength = (numSegments! - 1) * preset!.spacing
  const totalLengthWithSpacing = totalLengthWithPadding + spacingLength

  return (
    <div className="flex w-dvw flex-row flex-wrap justify-center gap-2 text-xs">
      <div>{JSON.stringify(preset)}</div>
      <div className="flex-shrink-0">length: {totalLength}</div>
      <div className="flex-shrink-0">|</div>
      <div className="flex-shrink-0">num segments: {numSegments}</div>
      <div className="flex-shrink-0">|</div>
      <div className="flex-shrink-0">padding: {padding}</div>
      <div className="flex-shrink-0">|</div>
      <div className="flex-shrink-0">
        total length with padding: {totalLengthWithPadding}
      </div>
      <div className="flex-shrink-0">|</div>
      <div className="flex-shrink-0">spacing length: {spacingLength}</div>
      <div className="flex-shrink-0">|</div>
      <div className="flex-shrink-0">
        total length with spacing: {totalLengthWithSpacing}
      </div>
    </div>
  )
}

export default function DebugDrumbeam() {
  const preset = useCurrentPreset()
  const selectedSegment = useSelectedSegment()

  const padding = calculatePadding(preset!.segments.length, preset!.spacing)
  const paddingLeft = Math.floor(padding / 2)

  const leds: Led[] = new Array(NUM_LEDS).fill({ color: "black" })

  for (let i = 0; i < preset!.segments.length; i++) {
    for (let j = 0; j < preset!.segments[i].width; j++) {
      const index = preset!.segments[i].startPosition! + j
      leds[index] = {
        color: preset!.segments[i].colorFront,
      }
    }
  }
  const length = leds.length
  for (let i = length - paddingLeft; i < length; i++) {
    leds[i] = {
      color: "black",
    }
  }
  useEffect(() => {
    calculatePositions()
  }, [])
  const emptyArray = new Array(NUM_LEDS).fill({ color: "black" })
  return (
    <div className="flex w-dvw flex-col items-center justify-center text-xs">
      <div className="flex flex-row gap-2">
        <div>preset: {preset?.name}</div>
        <div>segments: {preset?.segments.length}</div>
        <div>selectedSegment: {selectedSegment}</div>
      </div>
      <div className="flex gap-1 rounded p-2">
        {emptyArray.map((led, i) => (
          <div
            style={{
              backgroundColor: led.color,
              display: "inline-block",
            }}
            className="h-1 w-1 flex-shrink-0 rounded-full"
            key={i}
          />
        ))}
      </div>
      <div className="mt-4">
        <div className="flex gap-1 rounded p-2">
          {leds.map((led, i) => (
            <div
              key={i}
              style={{
                backgroundColor: led.color,
                display: "inline-block",
              }}
              className="h-1 w-1 flex-shrink-0 rounded-full"
            />
          ))}
        </div>
      </div>
    </div>
  )
}
