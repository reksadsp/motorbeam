import { useThrottle } from "@uidotdev/usehooks"
import { HexColorPicker } from "react-colorful"
import { SettingsLabel } from "../settings-label"
import { useEffect, useState, useRef, useCallback } from "react"
import { DEBAUNCE_TIME } from "../../../constants"
import "./colorpicker.styles.css"
import { cn } from "@/lib/utils"
type ColorPickerProps = {
  /** The current color value in hex format */
  color: string
  /** Callback fired when the color changes */
  onChange: (color: string) => void
  /** Debounce time in milliseconds for the onChange callback */
  debounceTime?: number
  className?: string
  /** Whether the color picker is disabled */
  disabled?: boolean
}

export function ColorPicker({
  color,
  onChange,
  debounceTime = DEBAUNCE_TIME,
  className,
  disabled = false,
}: ColorPickerProps) {
  const [internalColor, setInternalColor] = useState(color)
  const throttledOnChange = useThrottle(internalColor, debounceTime)
  const isUserChange = useRef(false)

  // Update internal color when prop changes, but only if not from user interaction
  useEffect(() => {
    if (!isUserChange.current) {
      setInternalColor(color)
    }
    isUserChange.current = false
  }, [color])

  // Trigger onChange only for user-initiated changes
  useEffect(() => {
    if (isUserChange.current) {
      onChange(throttledOnChange)
    }
  }, [throttledOnChange, onChange])

  const handleColorChange = useCallback(
    (newColor: string) => {
      if (disabled) return
      isUserChange.current = true
      setInternalColor(newColor)
    },
    [disabled],
  )

  return (
    <HexColorPicker
      className={cn(
        "color-picker",
        className,
        disabled && "pointer-events-none opacity-50",
      )}
      color={internalColor}
      onChange={handleColorChange}
    />
  )
}

type LabeledColorPickerProps = ColorPickerProps & {
  label: string
}

export function LabeledColorPicker({
  label,
  ...colorPickerProps
}: LabeledColorPickerProps) {
  return (
    <div>
      <SettingsLabel label={label} />
      <ColorPicker {...colorPickerProps} className="h-12" />
    </div>
  )
}
