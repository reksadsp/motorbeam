"use client"

import { SettingsLabel } from "@/components/settings-label"
import * as RadixSlider from "@radix-ui/react-slider"
import { ElementRef, useRef } from "react"

interface BaseSliderProps {
  title?: string
  min?: number
  max?: number
  step?: number
  className?: string
  trackClassName?: string
  rangeClassName?: string
  thumbClassName?: string
}

interface SingleSliderProps extends BaseSliderProps {
  value: number
  onChange: (value: number) => void
  mode: "single"
}

interface RangeSliderProps extends BaseSliderProps {
  value: [number, number]
  onChange: (value: [number, number]) => void
  minStepsBetweenThumbs?: number
  mode: "range"
}

type ElasticSliderProps = SingleSliderProps | RangeSliderProps

const defaultClasses = {
  root: "relative flex w-full grow cursor-grab touch-none select-none items-center active:cursor-grabbing",
  track:
    "relative isolate h-11 lg:h-10 grow overflow-hidden rounded-xl bg-primary/40 border border-primary/30",
  range:
    "absolute h-full bg-primary duration-150 ease-out rounded-xl transition-none ",
  thumb:
    "flex h-11 lg:h-10 w-10 rounded-2xl duration-150 bg-neutral-600 hover:bg-neutral-500 ease-out focus:outline-none relative items-center justify-center",
  container: "w-full",
  trackContainer: "flex h-full grow relative ",
  sliderContainer:
    "flex w-full touch-none select-none items-center justify-center",
  title:
    "mb-6 text-sm font-medium text-gray-500 dark:text-gray-700 flex text-center justify-center gap-2",
}

export default function ElasticSlider({
  title,
  min = 0,
  max = 127,
  step = 1,
  mode,
  value,
  onChange,
  className,
  trackClassName,
  rangeClassName,
  thumbClassName,
  ...rest
}: ElasticSliderProps) {
  const ref = useRef<ElementRef<typeof RadixSlider.Root>>(null)

  const handleValueChange = (values: number[]) => {
    if (mode === "single") {
      const singleOnChange = onChange as (value: number) => void
      singleOnChange(Math.floor(values[0]))
    } else {
      const rangeOnChange = onChange as (value: [number, number]) => void
      const { minStepsBetweenThumbs = 1 } = rest as {
        minStepsBetweenThumbs?: number
      }
      const rangeValue = value as [number, number]

      // Ensure minimum separation
      let newMin = Math.floor(values[0])
      let newMax = Math.floor(values[1])

      // Ensure the values don't cross or overlap
      if (newMax < newMin + minStepsBetweenThumbs) {
        const v0Changed =
          Math.abs(newMin - rangeValue[0]) > Math.abs(newMax - rangeValue[1])
        if (v0Changed) {
          newMin = Math.min(newMin, newMax - minStepsBetweenThumbs)
        } else {
          newMax = Math.max(newMax, newMin + minStepsBetweenThumbs)
        }
      }

      if (newMin !== rangeValue[0] || newMax !== rangeValue[1]) {
        rangeOnChange([newMin, newMax])
      }
    }
  }

  const currentValue =
    mode === "single" ? [value as number] : (value as [number, number])
  const { minStepsBetweenThumbs } = rest as { minStepsBetweenThumbs?: number }

  return (
    <div className={`${defaultClasses.container} ${className || ""}`}>
      {title ? (
        <div className={defaultClasses.title}>
          <SettingsLabel label={title} />
          {/* Value display removed from here */}
        </div>
      ) : null}

      <div className={defaultClasses.sliderContainer}>
        <RadixSlider.Root
          ref={ref}
          value={currentValue}
          onValueChange={handleValueChange}
          min={min}
          max={max}
          step={step}
          minStepsBetweenThumbs={minStepsBetweenThumbs}
          className={`${defaultClasses.root} ${className || ""}`}
        >
          <div className={defaultClasses.trackContainer}>
            <RadixSlider.Track
              className={`${defaultClasses.track} ${trackClassName || ""}`}
            >
              <RadixSlider.Range
                className={`${defaultClasses.range} ${rangeClassName || ""}`}
              />
            </RadixSlider.Track>
          </div>

          {currentValue.map((val, index) => (
            <RadixSlider.Thumb
              key={index}
              className={`${defaultClasses.thumb} ${thumbClassName || ""}`}
              aria-label={
                mode === "single"
                  ? "Value"
                  : index === 0
                    ? "Minimum value"
                    : "Maximum value"
              }
            >
              <span className="select-none text-xs text-gray-300">{val}</span>
            </RadixSlider.Thumb>
          ))}
        </RadixSlider.Root>
      </div>
    </div>
  )
}

// For backwards compatibility
export function RangeSlider(props: Omit<RangeSliderProps, "mode">) {
  return <ElasticSlider {...props} mode="range" />
}
