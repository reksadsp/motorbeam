import { MAX_SPACING, MIN_SPACING } from "../../constants"
import clsx from "clsx"
import { motion } from "framer-motion"
import { useId } from "react"
import { SettingsLabel } from "./settings-label"
export function PickSpacing({
  value,
  onChange,
  label = "Spacing",
}: {
  value: number
  onChange: (spacing: number) => void
  label?: string
}) {
  const id = useId()
  const spacingValues = Array.from(
    { length: MAX_SPACING - MIN_SPACING + 1 },
    (_, i) => i + MIN_SPACING,
  )

  return (
    <div>
      <SettingsLabel label={label} />
      <br />
      <div className="flex gap-4 rounded-xl bg-secondary px-[0.4rem] py-[0.4rem]">
        {spacingValues.map((spacing) => (
          <button
            type="button"
            key={spacing}
            onTouchStart={() => onChange(spacing)}
            onMouseDown={() => onChange(spacing)}
            className={clsx(
              "relative h-9 flex-1 rounded-lg text-center font-medium transition-all duration-100",
              value === spacing
                ? ""
                : "text-muted-foreground hover:bg-muted-foreground/10 active:scale-[0.7] active:bg-muted-foreground/20",
            )}
          >
            {typeof value === "number" && value === spacing ? (
              <motion.span
                // use id to keep it from jumping around between different pages
                layoutId={`spacing-bubble-${id}`}
                className="absolute inset-0 z-10 !rounded-lg bg-primary"
                style={{ borderRadius: 6 }}
                transition={{
                  type: "spring",
                  stiffness: 600,
                  damping: 50,
                  duration: 0.3,
                }}
              />
            ) : null}
            <span className="relative z-20">{spacing}</span>
          </button>
        ))}
      </div>
    </div>
  )
}
