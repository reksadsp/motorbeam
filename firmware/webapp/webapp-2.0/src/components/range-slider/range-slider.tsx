import RangeSlider, {
  ReactRangeSliderInputProps,
} from "react-range-slider-input"
import "./range-slider.css"

import { SettingsLabel } from "../settings-label"

export function Slider(props: ReactRangeSliderInputProps) {
  return <RangeSlider {...props} />
}

export function LabeledSlider({
  label,
  ...props
}: { label: string } & ReactRangeSliderInputProps) {
  return (
    <div>
      <SettingsLabel label={label} />
      <Slider {...props} />
    </div>
  )
}
