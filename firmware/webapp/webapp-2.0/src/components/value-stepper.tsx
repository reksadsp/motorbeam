import { SettingsLabel } from "@/components/settings-label"
import { cn } from "@/lib/utils"
import { Minus, Plus } from "lucide-react"
import { Button } from "./ui/button"
import NumberFlow from "@number-flow/react"

interface ValueStepperProps {
  value: number | string | React.ReactNode
  increment: () => void
  decrement: () => void
  incrementDisabled?: boolean
  decrementDisabled?: boolean
}

interface ValueStepperOctaverProps {
  value: number | string | React.ReactNode
  increment: () => void
  decrement: () => void
  octaveup: () => void
  octavedown: () => void
  incrementDisabled?: boolean
  decrementDisabled?: boolean
}

export function ValueStepperButton({
  children,
  onClick,
  disabled,
  className,
}: {
  children: React.ReactNode
  onClick: () => void
  disabled?: boolean
  className?: string
}) {
  return (
    <Button
      onClick={onClick}
      disabled={disabled}
      className={cn("m-0 h-10 w-12 rounded-xl", className)}
    >
      {children}
    </Button>
  )
}

export function ValueStepper({
  value,
  increment,
  decrement,
  incrementDisabled,
  decrementDisabled,
}: ValueStepperProps) {
  const isNumber = typeof value === "number"
  return (
    <div className="flex w-full items-center justify-between">
      <ValueStepperButton onClick={decrement} disabled={decrementDisabled}>
        <Minus />
      </ValueStepperButton>
      <div className="flex flex-col items-center justify-center gap-2">
        <div
          className={cn(
            "grid w-32 place-items-center text-center text-lg font-semibold",
          )}
        >
          {isNumber ? (
            <NumberFlow value={value} transformTiming={{ duration: 200 }} />
          ) : (
            value
          )}
        </div>
      </div>
      <ValueStepperButton onClick={increment} disabled={incrementDisabled}>
        <Plus />
      </ValueStepperButton>
    </div>
  )
}

export function OctaverStepper({
  value,
  increment,
  decrement,
  octaveup,
  octavedown,
  incrementDisabled,
  decrementDisabled,
}: ValueStepperOctaverProps) {
  const isNumber = typeof value === "number"
  return (
    <div className="flex w-full items-center justify-between gap-6">
      <ValueStepperButton onClick={octavedown} disabled={decrementDisabled}>
        OKT
      </ValueStepperButton>

      <ValueStepperButton onClick={decrement} disabled={decrementDisabled}>
        <Minus />
      </ValueStepperButton>

      <div className="gap- flex w-full flex-col items-center justify-center">
        <div
          className={cn(
            "w-26 grid place-items-center text-center text-lg font-semibold",
          )}
        >
          {isNumber ? (
            <NumberFlow value={value} transformTiming={{ duration: 200 }} />
          ) : (
            value
          )}
        </div>
      </div>

      <ValueStepperButton onClick={increment} disabled={incrementDisabled}>
        <Plus />
      </ValueStepperButton>

      <ValueStepperButton onClick={octaveup} disabled={incrementDisabled}>
        OKT
      </ValueStepperButton>
    </div>
  )
}

export function LabeledValueStepper({
  label,
  value,
  increment,
  decrement,
  incrementDisabled,
  decrementDisabled,
  children,
  className,
}: { label: string } & ValueStepperProps & {
    children?: React.ReactNode
    className?: string
  }) {
  return (
    <div
      className={cn("flex w-full flex-col items-center pb-2 pt-4", className)}
    >
      <SettingsLabel label={label}>{children}</SettingsLabel>
      <ValueStepper
        value={value}
        increment={increment}
        decrement={decrement}
        incrementDisabled={incrementDisabled}
        decrementDisabled={decrementDisabled}
      />
    </div>
  )
}

export function LabeledValueStepperOctaver({
  label,
  value,
  increment,
  decrement,
  octaveup,
  octavedown,
  incrementDisabled,
  decrementDisabled,
  children,
  className,
}: { label: string } & ValueStepperOctaverProps & {
    children?: React.ReactNode
    className?: string
  }) {
  return (
    <div
      className={cn(
        "inline-flex w-full flex-col items-center pb-2 pt-4",
        className,
      )}
    >
      <SettingsLabel label={label}>{children}</SettingsLabel>
      <OctaverStepper
        value={value}
        increment={increment}
        decrement={decrement}
        octaveup={octaveup}
        octavedown={octavedown}
        incrementDisabled={incrementDisabled}
        decrementDisabled={decrementDisabled}
      />
    </div>
  )
}
